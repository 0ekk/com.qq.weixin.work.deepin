#!/bin/bash
# Type Chinese into test windows and compare where Wine puts the input method with where the text is. Uses its own X server, D-Bus session, fcitx5 and prefix.
# Usage: tests/ime.sh WINE WEB WORK [NAMES] -- the unpacked Wine of a release, a directory with libcef.dll (the client's compatible_web, or the
# newer engine that WeCom downloads to Tencent/WXWork/cef), a work directory, which tests to run, for example "web" (all by default)
# Needs Xvfb, xdotool, dbus-run-session, fcitx5 with fcitx5-rime, clang and ld. Leaves pictures of the screen in WORK if ImageMagick is installed.
set -euo pipefail
ulimit -c 0
tests=$(cd "$(dirname "$0")" && pwd)
wine=$(realpath "$1") web=$(realpath "$2")
mkdir -p "$3" && cd "$3"
work=$PWD
mkdir -p home/.config/fcitx5/conf run
chmod 700 run
[ -d web ] || cp -a --reflink=auto "$web" web

build() {  # PROGRAM CPU EMULATION WINE-DIRECTORY ENTRY
  clang --target=$2-windows-gnu -ffreestanding -fshort-wchar -O1 -w -c "$tests/$1.c" -o $1.o
  ld -m $3 -e $5 --subsystem console $1.o -L "$wine/lib/wine/$4" -limm32 -luser32 -lkernel32 -o $1.exe
}
build wine-imetest i686 i386pe i386-windows _start
if file -L web/libcef.dll | grep -q x86-64; then build cef-imetest x86_64 i386pep x86_64-windows start; else build cef-imetest i686 i386pe i386-windows _start; fi
mv cef-imetest.exe web/
cat > home/.config/fcitx5/profile <<'EOF'
[Groups/0]
Name=Default
Default Layout=us
DefaultIM=rime
[Groups/0/Items/0]
Name=keyboard-us
[Groups/0/Items/1]
Name=rime
[GroupOrder]
0=Default
EOF

cat > session.sh <<'EOF'
# usage: session.sh STYLE NAME PROGRAM [ARGUMENTS]
name=$1-$2 program=$3; shift 3
: > "$name.log"
fcitx5 --disable=wayland,waylandim,notifications,notificationitem,kimpanel &> /dev/null & fcitx=$!
sleep 4
start() { (cd "$(dirname "$program")"; WINEDEBUG=-all,+xim exec "$WINE" "./$(basename "$program")" "$@") &>> "$name.log" & }
[ "$name" = "${name%web}" ] || start window
start "$@"
for _ in {1..200}; do window=$(xdotool search --onlyvisible --name '^imetest$' 2> /dev/null | tail -1); [ -z "$window" ] || break; sleep 0.1; done
xdotool windowfocus --sync "$window"; sleep 8
[ "$name" = "${name%web}" ] || { xdotool mousemove 440 320 click 1; sleep 1; xdotool type --delay 80 'abc '; }
xdotool key ctrl+space; sleep 1; xdotool key n; sleep 0.4; xdotool key i; sleep 2
! command -v import > /dev/null || import -window root "$name.png"
xdotool getwindowgeometry "$window" | sed -n 's/.*Position: \([0-9]*\),\([0-9]*\).*/window \1 \2/p' >> "$name.log"
xdotool key Escape
WINEDEBUG=-all "$WINESERVER" -k
kill $fcitx
EOF

run() {
  env -i PATH=/usr/bin HOME="$work/home" USER="$(id -un)" LANG=zh_CN.UTF-8 XDG_RUNTIME_DIR="$work/run" DISPLAY=:99 XMODIFIERS=@im=fcitx WINEPREFIX="$work/prefix" \
    WINEDLLOVERRIDES='mscoree,mshtml,winemenubuilder.exe=' WINE="$wine/bin/wine" WINESERVER="$wine/bin/wineserver" LD_LIBRARY_PATH="$wine/lib" "$@"
}
Xvfb :99 -screen 0 1280x900x24 &> /dev/null & trap 'kill $!' EXIT
sleep 1
[ -e prefix/system.reg ] || run env WINEDEBUG=-all "$wine/bin/wine" wineboot --init &> /dev/null
run "$wine/bin/wineserver" -w

failed=0
for style in position callbacks; do
  # fcitx5 draws the typed letters itself (its default), or the program does.
  echo "UseOnTheSpot=$([ $style = position ] && echo False || echo True)" > home/.config/fcitx5/conf/xim.conf
  for name in ${4:-s w c q m x web}; do
    # With callbacks an old candidate position goes before the caret.
    [ $style-$name != callbacks-m ] || continue
    if [ $name = web ]; then command=(web/cef-imetest.exe --no-sandbox --disable-gpu --lang=zh-CN); else command=(wine-imetest.exe $name); fi
    run dbus-run-session -- bash session.sh $style $name "${command[@]}" &> /dev/null || true
    # The text field of the page is at 200,150 in the window; the other windows print where their text is.
    tr -d '\r' < $style-$name.log | awk -v name="$style $name" '
      / spot / { split($NF, p, ","); x = p[1]; y = p[2]; found = 1 }
      /editor position/ { split($5, p, ","); ex = p[1]; ey = p[2] }
      /^window / { if (ex) { ex -= $2; ey -= $3 } }
      END { if (!ex) { ok = found && x > 200 && x < 300 && y > 150 && y < 200 } else ok = found && x == ex && y >= ey && y <= ey + 20
            printf "%s %s: input method at %s\n", ok ? "ok  " : "FAIL", name, found ? x "," y : "no position"; exit !ok }' || failed=1
  done
done
exit $failed
