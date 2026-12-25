#!/bin/bash
# Is the toolbar for screen sharing complete on the screen after it was invisible? Runs wine-toolbartest.c in a KWin session of its own that shows nothing.
# Usage: tests/toolbar.sh WINE WORK [LIBRARY] -- the unpacked Wine of a release, a work directory, a library to preload
# Needs kwin_wayland, Xwayland, dbus-run-session, python-gobject, clang and ld.
set -euo pipefail
here=$(dirname "$(realpath "$0")")
if [ "${4:-}" != inside ]; then
  mkdir -p "$2/run"
  chmod 700 "$2/run"
  wine=$(realpath "$1") work=$(realpath "$2") library=${3:+$(realpath "$3")}
  : > "$work/result"
  env -i PATH=/usr/bin HOME="$work" USER="$(id -un)" LANG=C.UTF-8 XDG_RUNTIME_DIR="$work/run" KWIN_SCREENSHOT_NO_PERMISSION_CHECKS=1 timeout 200 dbus-run-session \
    kwin_wayland --virtual --xwayland --width 1280 --height 960 --no-lockscreen --no-global-shortcuts --socket toolbar-test \
    --exit-with-session "bash $here/toolbar.sh $wine $work '$library' inside" &> "$work/kwin.log" || true
  cat "$work/result"
  [ -s "$work/result" ] && ! grep -q FAIL "$work/result"
  exit
fi
ulimit -c 0
wine=$1 library=$3; cd "$2"
unset WAYLAND_DISPLAY
export WINEPREFIX=$PWD/prefix WINEDEBUG=-all WINEDLLOVERRIDES='mscoree,mshtml,winemenubuilder.exe='
clang --target=i686-windows-gnu -ffreestanding -O1 -w -mno-stack-arg-probe -c "$here/wine-toolbartest.c" -o toolbar.o
ld -m i386pe -e _start --subsystem console toolbar.o -L "$wine/lib/wine/i386-windows" -luser32 -lgdi32 -lkernel32 -o toolbar.exe
[ -e prefix/system.reg ] || "$wine/bin/wine" wineboot --init
export WINE_X11_OWNED_FRAME=1
# The argument makes a preloaded library take the program for the meeting
python3 "$here/toolbar.py" env ${library:+LD_PRELOAD="$library"} "$wine/bin/wine" toolbar.exe wemeet.dll > result
"$wine/bin/wineserver" -k || true
