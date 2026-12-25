#!/bin/bash
# Does the title strip of WeCom's windows show what is drawn below it, and does it have the round corners of its window? Runs wine-captiontest.c in a KWin
# session of its own that shows nothing.
# Usage: tests/caption.sh WINE WORK [LIBRARY] -- the unpacked Wine of a release, a work directory, a library to preload
# Needs kwin_wayland, Xwayland, dbus-run-session, clang, ld and gcc.
set -euo pipefail
here=$(dirname "$(realpath "$0")")
if [ "${4:-}" != inside ]; then
  mkdir -p "$2/run"
  chmod 700 "$2/run"
  wine=$(realpath "$1") work=$(realpath "$2") lib=${3:+$(realpath "$3")}
  : > "$work/result"
  env -i PATH=/usr/bin HOME="$work" USER="$(id -un)" LANG=C.UTF-8 XDG_RUNTIME_DIR="$work/run" timeout 150 dbus-run-session \
    kwin_wayland --virtual --xwayland --width 1280 --height 900 --no-lockscreen --no-global-shortcuts --socket caption-test \
    --exit-with-session "bash $here/caption.sh $wine $work ${lib:--} inside" &> "$work/kwin.log" || true
  cat "$work/result"
  [ -s "$work/result" ] && ! grep -q FAIL "$work/result"
  exit
fi
ulimit -c 0
wine=$1; cd "$2"
unset WAYLAND_DISPLAY
export WINEPREFIX=$PWD/prefix WINEDEBUG=-all WINEDLLOVERRIDES='mscoree,mshtml,winemenubuilder.exe='
clang --target=i686-windows-gnu -ffreestanding -O1 -w -mno-stack-arg-probe -c "$here/wine-captiontest.c" -o caption.o
ld -m i386pe -e _start --subsystem console caption.o -L "$wine/lib/wine/i386-windows" -luser32 -lgdi32 -lkernel32 -o caption.exe
gcc -O1 -o pixel "$here/pixel.c" -lX11
[ -e prefix/system.reg ] || "$wine/bin/wine" wineboot --init
"$wine/bin/wineserver" -w
export WINE_X11_OWNED_FRAME=1 WINE_X11_FRAME_ATTACHED_CLASSES=CaptionStrip WINE_X11_FRAME_CAPTION_CLASSES=CaptionStrip
[ "$3" = - ] || export LD_PRELOAD=$3:$wine/lib/libX11.so.6
"$wine/bin/wine" caption.exe | while read -r phase colour width corners; do
  sleep 1
  if [ "$corners" = round ]; then edge=00000000; else edge=ffffffff; fi
  case $colour in red) want=ff0000;; green) want=00ff00;; blue) want=0000ff;; esac
  # the strip, the body below it, the corner of the strip, its last button
  read -r strip body corner button <<< "$(PIXEL_VERBOSE=1 env -u LD_PRELOAD ./pixel body 300 14 300 45 $((width - 1)) 0 $((width - 10)) 14)" || true
  text="$phase $colour $corners: strip $strip, body $body, corner $corner, button $button"
  # the strip adds a little of its own colour
  if [ "${body:2}" = "$want" ] && ((0x${strip:0:2} == 255 && (0x${strip:2} ^ 0x$want) % 0x1000000 < 0x20000)) && [ "$corner" = $edge ] && [ "$button" = ffffffff ]; then
    echo "ok   $text"; else echo "FAIL $text"; fi >> result
done
"$wine/bin/wineserver" -k
