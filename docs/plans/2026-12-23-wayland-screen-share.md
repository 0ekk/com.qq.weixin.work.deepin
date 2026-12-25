# WeCom meeting screen sharing under Wayland

Date: 2026-12-23. Package: deepin-wine-wecom 4.1.32.6005deepin11~spark1-1, developed as
com.qq.weixin.work.deepin 4.1.32.6005deepin11~spark1-2.

## Problem

Sharing the screen in WeCom's built-in meeting showed viewers a black picture on Wayland sessions.

1. **Black picture.** The meeting module (xcast) tries DXGI desktop duplication, which this Wine does not
   implement, and falls back to GDI BitBlt. Wine turns that into `XGetImage` on the X root window, which is
   always black under rootless Xwayland.
2. **Wrong cursor.** WeCom draws the cursor itself from `GetCursorPos`, i.e. `XQueryPointer`. Xwayland stops
   updating it while the pointer is over a Wayland window, so the drawn cursor freezes there.
3. **Blank sharing toolbar.** Xwayland (seen on 24.1.15 and 26.1.0) loses the contents of a window whose bounding
   shape is emptied and set again. Wine does that every time the toolbar expands. This happens without any of the
   changes below; it only became visible once sharing worked.
4. **Unreachable wineserver.** The default 10-day `/tmp` cleanup deletes the wineserver socket of a long-running
   WeCom. New wine commands then start a second server on the same prefix.

## Design

- `wecom-share-shim.c` -> `/usr/lib/wecom-share/libwecomshare.so`, preloaded into Wine. The winex11 driver links
  Xlib directly, so four functions are interposed:
  - `XGetImage`, `XCopyArea`: reads of the root window are served from shared memory. Everything else passes through.
  - `XQueryPointer`: reports the compositor's position while a capture runs and the pointer is over no X window.
  - `XShapeCombineRectangles`: in the meeting process (`wemeet.dll` in its command line), emptying the bounding
    shape of a 32-bit window empties the input shape instead. The window stays invisible and click-through.
- `wecom-share-helper`, user unit `wecom-share.service`: opens a ScreenCast portal session when the shim reports a
  read of at least 320x200, copies the PipeWire frames to `$XDG_RUNTIME_DIR/wecom-share.shm` (mode 0600), and closes
  the session and drops the frames 5 s after the last read. WeCom stops reading while the user picks a screen, so an
  unanswered permission dialog stays open for up to 120 s. On KWin the cursor position comes from a small KWin
  script loaded only while capturing.
- `wecom-share-launch`: new `Exec` of the desktop entry. Under X11 it runs the stock `run.sh` unchanged.
- `wecom-share.tmpfiles`: excludes `/tmp/.wine-*` from the periodic cleanup.

## Decisions

- **Preload instead of patching.** No file from the deb or the Wine prefix is modified, only the `Exec` line of the
  desktop entry. Removing the preload restores the stock behavior.
- **Portal instead of a KWin-only capture API.** The user grants access in the desktop's own dialog. The restore token
  is kept in `~/.local/state/wecom-share/restore-token`, so later shares start without a dialog.
- **Separate helper process.** Keeps PipeWire and D-Bus out of the Wine processes.
- **No shim lock across Xlib calls.** Wine calls `XGetImage` with the display locked, so a hook that holds the shim's
  own lock while calling Xlib from another thread deadlocks both.
- **One PipeWire remote per stream.** Two `pipewiresrc` elements on duplicates of one socket corrupt each other.
- **Helper restarted with WeCom.** Shim and helper share a struct guarded by a magic number. The launcher restarts the
  helper when WeCom is closed, so both match after an upgrade.
- **Embedded cursor without KWin.** Other compositors offer no position source. The cursor is then part of the
  picture, and WeCom's own stale cursor may appear as a second one.
- **`pipewiresrc` selects streams by serial.** `target-object` replaces the deprecated `path`, which remains only for
  portals older than ScreenCast version 6, because those do not report the serial.
- **Removing the package keeps user data.** The inherited `post_remove` deleted the Wine prefix of every user.
- **No `conflicts` with the old package name.** Pacman would offer to remove the old package, and that runs the old
  `post_remove`. The file conflict stops the install instead. The README documents the safe switch.
- **`arch` is `x86_64` only.** The shim is loaded by 64-bit Wine, and `.SRCINFO` already listed only `x86_64`.

## Impact

- New runtime dependencies: gst-plugin-pipewire, gst-plugins-base-libs, libnotify, libx11, libxext, python-gobject,
  xdg-desktop-portal (plus the backend of the desktop in use).
- After upgrading, quit WeCom once and start it again. Until then the launcher shows a notification.
- Security: once granted, processes of the same user can trigger a capture through the shared file without a new
  dialog. Revoke with `/usr/lib/wecom-share/wecom-share-helper --forget`.
- While the first permission dialog is open, the meeting window can stall for up to 2 s at a time, because the read
  waits for the first frame.
- WeCom's own screenshot tool probably benefits too, if it reads the root window the same way (not verified).

## Operation

- Logs: `journalctl --user -u wecom-share`. Set `WECOM_SHARE_LOG=/path/file` for the launcher to log root reads.
- `wecom-share-helper --fake` publishes test patterns instead of the screen.

## Tech debt

- **Xwayland scale.** What was cut: converting portal coordinates to X coordinates. Why: they are equal at scale 1,
  the only setup tested. Risk: with another Xwayland scale the picture is offset or has the wrong
  size. Replacement: scale stream position and size to the matching XRandR output. Marked in `wecom-share-helper`.
- **Upstream bug**, settled 2026-12-26. The `XShapeCombineRectangles` hook is gone. Xwayland 26.1.0 still loses the contents, but Wine 12 no longer empties the shape of a transparent window.

## Implementation record

2026-12-23, verified on KDE Plasma under Wayland with Xwayland scale 1:

- Real meeting, confirmed by a viewer with the version before packaging: picture, single cursor and toolbar are
  correct. Repeated without problems after the two fixes below, with the same shim and helper logic installed by hand.
- A review after the first package build found and fixed two defects:
  - Deadlock between a screen read and the toolbar hook. A two-thread stress program hung in 3 of 3 runs before the
    fix and in none of 7 after it. Wine was measured to hold the display lock during the read.
  - The first permission dialog closed itself after 5 s. After the fix, a dialog answered after 16 s was accepted, and
    the next read streamed within 0.3 s without a dialog.
- Package build with makepkg. Compared with the package before this change: five added files, one changed line (`Exec`), all other files
  identical.
- Binaries taken from the built package, driven by 32-bit Win32 test programs:
  - BitBlt of the whole desktop: completely black without the shim, the complete picture with it.
  - Toolbar pattern: content lost in 15 of 15 rounds without the shape hook, 0 of 30 with it. Same result on
    Xwayland 26.1.0: 15 of 15 without, 0 of 15 with it.
  - Helper with KWin made unavailable: frames arrive, no position override.
- Launcher branches with stubbed commands: X11, WeCom closed, running without shim, running with shim.
- tmpfiles rule: a dry run of the system cleanup reports `/tmp/.wine-<uid>` as ignored.
- The built package was installed as an upgrade: Wine prefix unchanged, WeCom starts with the packaged shim.
- After the rename to deepin-wine-wecom: installing over the old package stops with file conflicts and changes nothing.
  The switch described in the README keeps the Wine prefix and chat databases. Streams selected by serial deliver the
  complete picture.

Not verified: a real meeting after that install, compositors other than KWin, Xwayland scale other than 1,
WeCom's screenshot tool.

2026-12-26, the toolbar repair removed. `tests/toolbar.sh` repeats the toolbar pattern of 2026-12-23 and looks at the picture that KWin shows:

- Wine 12 without the shim: complete in 15 of 15 rounds, for six kinds of windows (with and without owner, activation, entry in the task bar and caption). Wine set no empty shape while the window was transparent.
- A plain X program that does what the old Wine did: complete in 0 of 15 rounds. So the test does see the fault, and it is still in Xwayland.
- Reading the X window instead of the screen does not show the fault: the X server keeps the contents.

Confirmed by the user the same day in a real meeting with package `-8`: the toolbar is complete.
