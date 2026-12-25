#!/bin/bash
# Which window gets the focus when the active one closes, while a program such as WeCom's mail has a helper window of one pixel? Uses a KWin session of
# its own that shows nothing. Usage: tests/focus.sh WINE WORK -- the unpacked Wine of a release, a work directory
# Needs kwin_wayland, Xwayland, xprop, dbus-run-session, clang and ld.
set -euo pipefail
if [ "${3:-}" != inside ]; then
  mkdir -p "$2/run"
  chmod 700 "$2/run"
  wine=$(realpath "$1") work=$(realpath "$2")
  rm -f "$work/result"
  env -i PATH=/usr/bin HOME="$work" USER="$(id -un)" LANG=C.UTF-8 XDG_RUNTIME_DIR="$work/run" timeout 120 dbus-run-session \
    kwin_wayland --virtual --xwayland --width 1280 --height 900 --no-lockscreen --no-global-shortcuts --socket focus-test \
    --exit-with-session "bash $(realpath "$0") $wine $work inside" &> "$work/kwin.log" || true
  cat "$work/result"
  ! grep -q FAIL "$work/result"
  exit
fi
ulimit -c 0
wine=$1; cd "$2"
unset WAYLAND_DISPLAY
export WINEPREFIX=$PWD/prefix WINEDEBUG=-all WINEDLLOVERRIDES='mscoree,mshtml,winemenubuilder.exe=' WINE_X11_OWNED_FRAME=1
clang --target=i686-windows-gnu -ffreestanding -O1 -w -c "$(dirname "$0")/wine-focustest.c" -o focus.o
ld -m i386pe -e _start --subsystem console focus.o -L "$wine/lib/wine/i386-windows" -luser32 -lkernel32 -o focus.exe
[ -e prefix/system.reg ] || "$wine/bin/wine" wineboot --init
"$wine/bin/wineserver" -w
active() { xprop -id "$(xprop -root _NET_ACTIVE_WINDOW | grep -o '0x[0-9a-f]*' | tail -1)" WM_NAME 2> /dev/null | sed 's/.*= //; s/"//g'; }
check() { local now; now=$(active) || now=none; if [ "$now" = "$2" ]; then echo "ok   $1: $now"; else echo "FAIL $1: ${now:-none}, expected $2"; fi >> result; }
"$wine/bin/wine" focus.exe back & sleep 3
"$wine/bin/wine" focus.exe front & sleep 2
check 'front window open' front
"$wine/bin/wine" focus.exe helper & sleep 2
check 'helper window shown' front
sleep 5
check 'front window closed' back
"$wine/bin/wineserver" -k
