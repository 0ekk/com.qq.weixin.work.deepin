#!/bin/bash
# Runs wine-hangtest.c, without and with title strips, in a KWin session of its own that shows nothing. Usage: tests/hang.sh WINE WORK -- the unpacked
# Wine of a release, a work directory. Needs kwin_wayland, Xwayland, dbus-run-session, clang and ld.
set -euo pipefail
here=$(dirname "$(realpath "$0")")
if [ "${3:-}" != inside ]; then
  mkdir -p "$2/run"
  chmod 700 "$2/run"
  wine=$(realpath "$1") work=$(realpath "$2")
  : > "$work/result"
  env -i PATH=/usr/bin HOME="$work" USER="$(id -un)" LANG=C.UTF-8 XDG_RUNTIME_DIR="$work/run" timeout 400 dbus-run-session \
    kwin_wayland --virtual --xwayland --width 1280 --height 960 --no-lockscreen --no-global-shortcuts --socket hang-test \
    --exit-with-session "bash $here/hang.sh $wine $work inside" &> "$work/kwin.log" || true
  cat "$work/result"
  [ -s "$work/result" ] && ! grep -q FAIL "$work/result"
  exit
fi
ulimit -c 0
wine=$1; cd "$2"
unset WAYLAND_DISPLAY
export WINEPREFIX=$PWD/prefix WINEDEBUG=-all WINEDLLOVERRIDES='mscoree,mshtml,winemenubuilder.exe='
clang --target=i686-windows-gnu -ffreestanding -O1 -w -mno-stack-arg-probe -c "$here/wine-hangtest.c" -o hang.o
ld -m i386pe -e _start --subsystem console hang.o -L "$wine/lib/wine/i386-windows" -luser32 -lgdi32 -lkernel32 -o hang.exe
[ -e prefix/system.reg ] || "$wine/bin/wine" wineboot --init
export WINE_X11_OWNED_FRAME=1 WINE_X11_FRAME_ATTACHED_CLASSES=HangStrip WINE_X11_FRAME_CAPTION_CLASSES=HangStrip
for arg in '' strips; do
  begin=$SECONDS
  # hang.exe prints a line per 10 windows, 400 in all
  timeout 150 "$wine/bin/wine" hang.exe $arg > log || true
  text="${arg:-no strips}: $(tail -n 1 log) of 400 windows, $((SECONDS - begin)) s"
  if [ "$(tail -n 1 log)" = 400 ]; then echo "ok   $text"; else echo "FAIL $text"; fi >> result
  "$wine/bin/wineserver" -k || true
done
