# Runs the command given as arguments (wine-toolbartest.c) and asks KWin for the picture on the screen each time it prints "grown". Reading the X window
# instead would miss the fault: the X server keeps the contents that the compositor does not get.
import os
import subprocess
import sys
import time

from gi.repository import Gio, GLib

bus = Gio.bus_get_sync(Gio.BusType.SESSION)


def complete():
    """Is at least 95 % of the big toolbar visible?"""
    read, write = os.pipe()
    fds = Gio.UnixFDList.new()
    handle = fds.append(write)
    result, _ = bus.call_with_unix_fd_list_sync(
        "org.kde.KWin", "/org/kde/KWin/ScreenShot2", "org.kde.KWin.ScreenShot2", "CaptureArea",
        GLib.Variant("(iiuua{sv}h)", (100, 300, 796, 114, {}, handle)), None, 0, 5000, fds, None)
    os.close(write)
    del fds  # holds a copy of the descriptor
    info = result.unpack()[0]
    with os.fdopen(read, "rb") as pipe:
        data = pipe.read()
    points = [data[y * info["stride"] + x * 4:][:3] for y in range(8, 106, 6) for x in range(8, 788, 9)]
    return sum(b > 200 and g < 60 and r > 200 for b, g, r in points) >= 0.95 * len(points)


test = subprocess.Popen(sys.argv[1:], stdout=subprocess.PIPE, text=True)
results = []
for line in test.stdout:
    if line.startswith("grown"):
        time.sleep(0.75)
        results.append(complete())
good = bool(results) and all(results)
print("ok  " if good else "FAIL", f"toolbar complete {sum(results)} of {len(results)}")
