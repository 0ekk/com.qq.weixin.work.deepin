#!/bin/bash
# Start WeCom while it runs, and right after it was closed, as after a package upgrade. Uses its own X server and data directory and does not log in.
# Usage: tests/restart.sh LIB WORK [LAUNCHER] -- LIB: /opt/wine-wecom or the same directory in an unpacked package; WORK: a new directory on the same file system
# Needs Xvfb, xdotool and dbus-run-session.
set -euo pipefail
if [ "${4:-}" != inside ]; then
  launcher=$(realpath "${3:-$(dirname "$0")/../wine-wecom}")
  mkdir "$2"
  work=$(realpath "$2")
  mkdir -m 700 "$work/run"
  exec env -i PATH=/usr/bin HOME="$work" USER="$(id -un)" LANG=zh_CN.UTF-8 XDG_RUNTIME_DIR="$work/run" XDG_DATA_HOME="$work/data" DISPLAY=:98 \
    dbus-run-session -- bash "$(realpath "$0")" "$(realpath "$1")" "$work" "$launcher" inside
fi
ulimit -c 0
new=$1 old=$2/old launcher=$3 prefix=$XDG_DATA_HOME/wine-wecom/prefix failed=0
cp -a --reflink=auto "$new" "$old"
Xvfb :98 -screen 0 1600x1000x24 &> /dev/null & x=$!
trap 'WINEPREFIX=$prefix "$new/wine/bin/wineserver" -k || true; kill $x' EXIT
sleep 1

start() { WINE_WECOM_LIB=$1 bash "$launcher" &> /dev/null & }
clients() {
  local pid n=0
  for pid in $(pgrep -u "$UID" -f '^C:.Program Files .x86..WXWork.WXWork\.exe'); do
    if grep -qzxF "WINEPREFIX=$prefix" "/proc/$pid/environ" 2> /dev/null; then n=$((n + 1)); fi
  done
  echo $n
}
wait_window() {  # sets left and top of the login window
  local id X Y WIDTH HEIGHT
  for _ in {1..120}; do
    for id in $(xdotool search --onlyvisible --class wxwork 2> /dev/null); do
      eval "$(xdotool getwindowgeometry --shell "$id" 2> /dev/null | grep -E '^(X|Y|WIDTH|HEIGHT)=[0-9]+$')"
      if [ "${WIDTH:-0}x${HEIGHT:-0}" = 300x420 ]; then left=$X top=$Y; return; fi
    done
    sleep 0.5
  done
  echo 'no login window'; exit 1
}
close_window() { xdotool mousemove $((left + 284)) $((top + 12)) click 1; while [ "$(clients)" != 0 ]; do sleep 0.1; done; }
check() { if [ "$2" = "$3" ]; then echo "ok   $1"; else echo "FAIL $1: $2, expected $3"; failed=1; fi; }
servers() { for pid in $(pgrep -u "$UID" -x wineserver); do grep -qzxF "WINEPREFIX=$prefix" "/proc/$pid/environ" 2> /dev/null && readlink "/proc/$pid/exe"; done | sort -u; }

for delay in 0 1 3; do
  start "$old"; wait_window; sleep 4
  close_window; sleep $delay
  start "$new"; wait_window; sleep 3
  check "closed, started $delay s later: server" "$(servers)" "$new/wine/bin/wineserver"
  check "closed, started $delay s later: client" "$(readlink "$prefix/drive_c/Program Files (x86)/WXWork")" "$new/app"
  close_window; sleep 8
done
start "$new"; start "$new"; wait_window; sleep 12
check 'started twice at once: clients' "$(clients)" 1
begin=$SECONDS; WINE_WECOM_LIB=$new timeout 60 bash "$launcher" &> /dev/null || true
check 'started while it runs: hands over' "$((SECONDS - begin < 8)) $(clients)" '1 1'
exit $failed
