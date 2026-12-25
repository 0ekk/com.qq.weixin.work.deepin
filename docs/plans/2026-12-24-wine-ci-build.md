# Building Wine for WeCom 5 on GitHub Actions

Date: 2026-12-24. Status: done. WeCom 5.0.13 runs on the Actions build, release `wine-12.0rc2-2`.

## Problem

WeCom 5.0.13 does not work well on a plain Wine: input methods, the notification area, window frames and embedded web pages need changes to Wine. The goals are:

- every build runs on GitHub Actions from public sources;
- the patches are in this repository and can be changed anywhere;
- nobody has to trust a binary that was built on somebody's machine.

## Design

Stages of the whole project: (1) Wine, (2) the Windows prefix (runtimes, fonts, registry), (3) the WeCom client, (4) launcher and fixes, (5) packages. This document covers stage 1.

- `patches/`: 13 patches for Wine 12.0-rc2 and one for the private libX11. `patches/README.md` lists the changes made here.
- `ci/prepare-source.sh`: fetches Wine by commit ID (GitHub mirror, then WineHQ GitLab), applies the patches and writes the source archive that the LGPL asks
  for. Fetches libX11 from the Ubuntu snapshot service.
- `ci/Dockerfile`, `ci/build-wine.sh`: the build, in a container without network. Base image and package versions are pinned.
- `.github/workflows/wine.yml`: builds after each push that changes one of these, or by hand.

## Decisions

- **Faults in Wine are fixed in the patches.** A fix outside of Wine has to undo Wine's work from a second X connection. The workarounds that
  the first package kept outside, because the user had tested them as they were, are in the patches since 2026-12-26.
- **A missing optional library fails the build.** Without CUPS, SDL2, unixODBC, Xxf86vm or Valgrind the build succeeds but lacks functions, for example printing.
  `ci/build-wine.sh` therefore requires CUPS and Xxf86vm.
- **No redistribution of WeCom, Microsoft runtimes or fonts.** They are downloaded from the vendors on the user's machine. Artifacts and releases of a public
  repository are public.

Impact: moving to a newer Wine is our work. The patches add about 9,300 lines. Their licence is LGPL-2.1-or-later.

## Limits

- GitHub runs `workflow_dispatch` only from the default branch.
- A standard runner for public repositories has 4 CPUs, 16 GB RAM and 6 hours per job. A run takes about 40 minutes and leaves 80 GB of disk free.
- Tencent's installer cannot be mirrored here. If Tencent removes a version, only a private copy helps.

## Implementation record

Commits before 2026-12-25 are not in the history of this repository any more: it was reduced to one commit when the project was renamed to `wecom-linux`.

### 2026-12-24, stage 1

- Official Wine commit a2dbe4e6354d plus the patches gives the same source tree on every machine; `ci/prepare-source.sh` prints its ID. Without patches the tree equals that of the
  official commit. If the first mirror fails, the second one is used.
- Two Actions runs were compared with an independent build of the same source: 11 of the 12 Linux files identical, `libX11.so.6` differs because it contains the build directory. The PE files
  differ only in the link time, the build ID and debug data.
- WeCom 5.0.13 was started on this build: it logs in, the main window appears, no crashes.

Finding for stage 2: Wine compares the modification time of `share/wine/wine.inf` with `.update-timestamp` in the prefix. The archive sets all times to 2026-01-01, so the first start
updated an existing prefix and stopped at the "install Mono" dialog. The launcher has to do the update itself and suppress that dialog.

### 2026-12-24, input shape of menus

Entries of the menus above WeCom's chat input could not be clicked. A recording of the X11 windows showed a 160x128 menu whose frame
window had an input shape of 160x2. The menu is created 160x4 large, unfolds, and then gets a new region with rounded corners. The
frame's input shape is made of the size, input shape and bounding shape of the windows inside, but a new bounding shape did not
compute it again. `0012` now does so after each change of the bounding shape and of the size (`sync_frame_input`).

Two earlier versions were wrong. The first blamed the new surface that a growing window gets and was pushed without a test of the
binary. The second covered the size only: it repaired an imitation of the menu that had no region, but not WeCom's menu. The lesson: a
reproduction counts only when it shows the same numbers as the recording of the real program.

The driver can be built alone in a few seconds, so test a patch that way before starting the long build: unpack
`wine-source.tar.zst`, run `configure --enable-win64 --without-mingw --disable-tests`, then
`make dlls/winex11.drv/winex11.so`, and put the file into a copy of the runtime.

Verified in a hidden KWin session with popups that unfold. Number of runs that ended with a too small input shape:

| Driver | Per-pixel alpha, no region | Rounded region |
| --- | --- | --- |
| Without the fix | 23 of 60 | not run |
| First version | 22 of 60 | not run |
| Second version | 0 of 60 | 26 of 36 |
| Third version | 0 of 30 | 0 of 72 |

All 48 variants with a managed window are right. In the client without a login, on Xvfb, the settings menu and a drop-down list react to
real clicks. The user confirmed on the real desktop that the entries of the menus above the chat input work.

The third version could freeze the whole program. The user opened WeCom's browser window and WeCom hung twice, the new window invisible
(opacity 0) in front of everything. Cause: a thread without windows can draw into a window of another thread and flush its surface. The patch then
computed the frame's input shape in that thread. For a resizable frame this asks `is_net_supported()`, which reads the thread's
`x11drv_thread_data`, a null pointer there. Wine turns such a crash in a system call into an error code, but the locks of the surface and of the window
data stayed taken, and every other thread waited for them. Menus are not resizable, so the menu tests could not show it.

Decision: `sync_frame_input()` computes only in a thread that has this data. Otherwise it posts `WM_X11DRV_CONFIGURE_OWNED_FRAME` with a
parameter to the thread of the window, which then computes it.

Verified with `tests/wine-hangtest.c` (six threads, two of them without windows, draw while 400 resizable windows open and close, in a hidden KWin session): the third version
hung in 9 of 9 runs before the tenth window. In the run examined for it, a thread without windows owned both locks. The fixed driver finished 4 of 4 runs. The menu test is still
right in 46 of 46 runs. With the fixed driver the user opened the window again and nothing froze.

### 2026-12-25, menus moved out of their frame

Found by the menu test: in about 1 of 9 runs of one variant (plain popup, activated, one jump in size) the input shape of the menu's frame was
160x128 at 200,200 instead of 0,0, so no click could reach the menu. The driver used until then had the same fault.

Cause, recorded with the X RECORD extension: `window_set_managed` in the patch marks the popup as managed because it was activated, then calls
`sync_owned_frame`, which decides again, without the activation, and takes the mark away. The body is mapped without a frame and KWin manages it. The next change of the window
makes the frame and moves the body into it. KWin lets go of the body at the same time and moves it to its place on the screen, 200,200, which is outside of the frame by
then. Mostly our next request comes later and repairs that, sometimes not. With other timing the menu stayed 4 pixels high or did not appear at all.

Fix in `0012`: `sync_owned_frame` keeps a window managed that already is. The body is in its frame before anything is mapped, so KWin never manages it.

Verified with `tests/wine-menutest.c` in a hidden KWin session: 60 of 60 runs of the bad variant right, before 3 of 40 wrong in the same setup. 137 of the 144 variants once and the
last 8 variants repeatedly: no wrong shape. Missing menus: 4 of 48 runs with the old driver, 0 of 168 with the fixed one. One earlier series with the fixed driver had 5 runs
without a record; it ran next to leftovers of a series that had been stopped by its time limit, which is the assumed reason. Freeze test 2 of 2 and caption test 7 of 7 (Xvfb
and KWin). Later confirmed with the Actions build and in WeCom.

### 2026-12-25, calls into a process that ends

Reported with the first installed package: after switching to dark mode and choosing to restart, WeCom hung; the drive file window opened from the chat input was
empty. Both had one cause, two minutes earlier, when a document was closed.

Cause: a fault of Wine itself, not of the patches for WeCom. `DuplicateHandle` with `DUPLICATE_CLOSE_SOURCE` on another process, and a few other calls, are executed by a thread of that
process: wineserver hands it a system APC and the caller waits without a limit. Chromium's browser process makes this call for its renderers all the time, also while they end.
Two cases never woke the caller:

1. The thread was killed after it had taken the APC and before it had reported the result. Nobody marked the APC as done.
2. A process ended itself with `TerminateProcess`. One of its killed threads held `fd_cache_mutex`. The remaining thread was then given an APC that needs this lock. It
   blocked, with signals blocked, and the process did not end either.

The I/O thread of `WXWorkWeb.exe` hung in case 1. Its main thread waited for the GPU process, whose data lay unread in the pipe. `WeMail.exe` waited for
the main thread to destroy a window, and `WXWork.exe` waited for `WeMail.exe` when it closed its own windows for the restart.

Fix in `0013`: a thread keeps a list of the APCs it is executing, and they are completed as "not run" when it dies. A process that is terminating gets no new calls, and calls that
are still queued to its last thread are cancelled. The callers get `STATUS_PROCESS_IS_TERMINATING`, as on Windows.

Decision: `TerminateThread` on a thread that holds `fd_cache_mutex`, and `ExitProcess` while another thread holds it, can still leave a process that does not end. The callers no
longer depend on it, and it has not been observed.

Verified with `tests/wine-apctest.c`, a process that keeps duplicating handles out of children that terminate themselves. Before: a hang within the first 10 children in 15 of 15 runs.
With only case 1 fixed: a hang after 0 to 47 children. With both: 2,500 children and 4.5 million calls without a hang. Freeze test 2 of 2, and the client starts to its login window.
The Actions build (51704795006, release `wine-12.0rc2-2`) differs from build 1 only in `wineserver` and in the time stamps of the DLLs. It passed the same tests: 1,500 children, freeze
test 2 of 2, caption test 7 of 7, 40 of 40 menus. In WeCom, with package release 2: the user reports that everything works, 8 web pages were closed in the first 7 minutes, and WeCom's own monitor recorded no hang. The colour mode
had been stored before the upgrade, so a restart from within WeCom is not in the logs of that session.

### 2026-12-25, candidate window in web pages

Reported: in WeCom Docs the candidate window of the Chinese input method stayed in the upper left corner of the window. The chat input was right.

Two faults, and each one alone is enough for this:

1. Chromium used the Text Services Framework, which does not pass on positions in Wine. That is changed in the client, see "input methods in web pages" in
   `2026-12-24-wecom5-package.md`.
2. With IMM32, Chromium only calls `ImmSetCandidateWindow` and moves a caret that it never shows. fcitx5 draws the typed letters itself unless "Use On The Spot Style" is set. For such
   input methods (`XIMPreeditPosition`) the driver ignored candidate positions, because the position then belongs to the text. A hidden caret is ignored as well, so nothing was sent.

Fix in `0002`: the driver sends the candidate position in this case too, but reports that it does not settle the matter. A caret or composition position that an ordinary editor sets therefore
still replaces it, also when an old candidate position is left in the input context.

Impact: programs that set both, such as Qt, now get the candidate window below the line instead of on top of it.

Verified with `tests/ime.sh`: it types into six kinds of windows and into a page in WeCom's own `libcef.dll`, on a separate X server with its own fcitx5, in both styles of fcitx5: 13 of 13 right,
with the installed version 9 of 13. Freeze test 3 of 3. In WeCom the user confirmed it. While they typed, WeCom sent 110 positions from two windows; before, the window of the document
had sent none. The Actions build (51737662492, release `wine-12.0rc2-3`) differs from build 2 only in `winex11.so` and in time stamps, and passed the same test, the freeze test 2 of 2 and
500 processes of `tests/wine-apctest.c`. The caption and menu tests were not repeated, because `window.c` is unchanged.

Lesson: a first version had only the second fix and changed nothing for the user. The test window had copied what Chromium does with IMM32, but the real page did not use IMM32. A recording of
the X requests of the real program showed that within a minute.

### 2026-12-25, one commit and a new name

Decision by the user: the project is called `wecom-linux` and its history starts with one commit. The package keeps the name `wine-wecom`, so nothing changes on installed systems.

- The package on Deepin Wine (WeCom 4.1.32) is on the branch `4.1.32.6005`, with a history of its own. The deb it needs is in the pre-release of the same name.
- The tags of the Wine releases point to the first commit. The exact source of each build is `wine-source.tar.zst` in its release.
- GitHub redirects the old address of the repository, also for downloads from releases. This ends if a new repository gets the old name, so do not create `deepin-wine-wecom` again.

### 2026-12-25, caret position from the Text Services Framework

Asked by the user: move the fixes that work around Wine into Wine. This is the first one. It replaces the byte that `patch-client.py` changed in `libcef.dll` to keep Chromium away from the
Text Services Framework (TSF). WeCom has meanwhile downloaded a second web engine (CEF 129) into its data directory. It does not use it yet, and the name of that feature is not in it.

Cause: a program with TSF hands its text to `msctf` and reports when the layout changes. A text service would then ask where the caret is. Wine has none, because the input method of the
host is reached through IMM32, and `OnLayoutChange` was a stub. Nobody asked.

Fix in `0002`: `OnLayoutChange` requests a read lock, asks the text store for the rectangle of the caret, and passes it to IMM32 as composition and candidate position. Only the document with
the focus counts. The view is asked for, because Chromium passes 0 instead of its own number.

Impact: applies to every program with TSF and both web engines. If the input method lets the program draw the typed letters ("Use On The Spot Style" in fcitx5, off by default), Wine
draws them in a small window at the caret, not underlined in the page as with the changed `libcef.dll`. Passing the letters on through TSF would be much more code.

Verified with `tests/ime.sh` and a local build of `msctf.dll`, both engines without the change for TSF: before, 4 of 4 page tests wrong; now 4 of 4 right, and all 13 tests with CEF 107. Two words
typed one after the other arrive in the page, and the second candidate window is at the new caret. The test now puts the page into a window of another process, as WeCom does.
The Actions build (51751284590, release `wine-12.0rc2-4`) differs from build 3 only in `msctf.dll` and in time stamps. It passed the same tests, also with a prefix made by build 3. The freeze, caption and menu tests were
not repeated. In WeCom, with package release 5, the user confirmed the candidate window.

Lesson: Wine loads its own DLLs from its library directory, not from the prefix. Two test runs had used the first version of the DLL, because only the copy in the prefix was new.

### 2026-12-25, three workarounds replaced

Continues the move of fixes into Wine. Each of them replaces a change of WeCom's files or a part of the preloaded library.

1. **Web pages stay blank with CEF 107** (`0005`). Windows makes a copy-on-write page of a program writable when it is written to. Wine keeps calling it copy-on-write (bug 53835, and a `todo_wine` in its
   test `loader.c`). V8 checks this before it makes its flags read-only, and ends the process. The earlier note that this only happens with the shared copy of `libcef.dll` was wrong: the page stays blank
   with and without sharing. CEF 129 accepts both answers.
   Fix: `NtProtectVirtualMemory` reports such a page as writable if the program makes it read-only. Rejected: finding out whether the page was written. `/proc/self/pagemap` cannot tell for sections that are
   not aligned in the file, because Wine reads them into private memory at once, and 1,662 of Wine's own tests failed. Catching every write is what wine-staging does, but switched off by default. Known limit: a page
   that was never written is reported as writable too in this one case.
2. **The mail program takes the focus** (`0012`). It has a transparent topmost tool window of one pixel that only watches the monitors. The patch hands topmost tool windows to the window manager, which gave this
   one the focus when the active window closed. Now windows of one pixel are left out until they grow. A growing one then took the focus, because the mark "shown without activation" stayed on the
   old X window when it got a frame. The new frame gets the mark now.
3. **Files of the drive** (`0003`). Wine has no NTFS streams and makes a file "name:stream". Such a name now gets a leading dot if no file has it already. This is one place in `lookup_unix_name`; a real
   implementation of streams would be much more code. Known limit as before: when a file is renamed, its streams keep the old name. Replaced the same day, see "streams in extended attributes" below.

Verified with a local build in the image of `ci/Dockerfile`:

- `tests/ime.sh` with both web engines as delivered, with and without sharing: 8 of 8. With release 4 the page in CEF 107 as delivered is blank.
- Wine's own tests `loader`, `virtual` and `file` of kernel32, 32 and 64 bit, 1.24 million checks: the same failures as with release 4.
- `tests/focus.sh`, new: with release 4 the helper window gets the focus, now the window behind does. 72 menus of `tests/wine-menutest.c` have the same windows as with release 4.
- `tests/streams.c`: all passed, without the preloaded library.

### 2026-12-25, streams in extended attributes

A leading dot does not help who lets the file manager show hidden files, and seven files per download are too many to look at. The code of the drive (`WXDrive/node.js`) also shows what depends on this data: without it
the drive may take a file of its own for a new one and upload it, or keep a "conflict" copy when the file changes on the server. With files beside the file, moving or renaming it was enough to lose the data.

Decision: Wine keeps the stream "file:stream" in the extended attribute `user.DosStream.stream:$DATA` of the file, as Samba does; Wine uses Samba's format for the DOS attributes, too. The data then follows the file when it is
moved or renamed and ends with it, as on NTFS. The drive itself uses extended attributes on macOS. Rejected: one directory for all streams, because moves in a file manager and renamed folders would still separate them;
one hidden directory per folder, because it stays visible and has the same problem with single files.

How it works (`0003`):

- `find_stream` in `ntdll` finds the attribute without regard to case and hands the name "file/:stream" to wineserver, which checks that no real file has it.
- wineserver opens a temporary file with the content (`open_stream`) and writes it back when the last handle is closed (`close_stream`). Programs read and write it like any file.
- Files from earlier versions, with and without the dot, are still found and used.
- On a file system without extended attributes, for a stream whose file does not exist, and for content that does not fit (4 KB in all on ext4, 64 KB at most), the stream is a file with a leading dot as before.

Known limits: two programs that have the same stream open at the same time do not see each other's changes, the last one to close it wins. If a file is moved while one of its streams is open for writing, that change is lost.
`CopyFile` still does not copy streams, and Wine does not list them (`FindFirstStreamW`).

Verified with a local build:

- `tests/streams.c`: 17 of 17 on btrfs and tmpfs, among them moving and deleting the file, directories, 100,000 bytes, names that differ in case, files from earlier versions.
- `tests/streams.js` with `WXDrive.exe`, which is Node.js: the drive's way to read and write works, size and time of the file do not change, the directory shows no other names. With release 5 the data was lost after a move.
- The drive gets a change event for the file. Its code compares size and time before it uploads anything, and these do not change.
- Wine's tests `file`, `change`, `volume` and `process` of kernel32, `file`, `directory`, `change` and `info` of ntdll, `file` of kernelbase, 32 and 64 bit: the same results as with release 5, no failures.

### 2026-12-26, title strips and corners

The last two workarounds for windows move from the preloaded library into `winex11` (`0012`). The library watched the windows of Wine from a thread and an X connection of its own, had to guess which window is a
title strip, and compared pixels to find out whether something had changed. Wine knows all of this.

1. **Strips show old contents.** A strip shows a blended copy of the window below it. Wine renewed it only when it had drawn into that window itself, not after drawing by a child window or another process. Now the
   thread of the window gets an event from the X damage extension (`watch_owned_caption`, `damage_notify_event` in `xrender.c`) and blends the strip again if the drawing touches it. This cannot repeat itself, because
   blending draws only into the strip. The three functions of `libXdamage.so.1` are loaded at run time and declared in the source, because the build image has no header for them; without the library the strips behave as before.
2. **White corners.** A strip gets the shape of its window as its clip shape whenever that shape changes (`sync_caption_clip`, called by `update_frame_input`), and loses it when the window has none, for example maximized.

Verified with a local build, without the preloaded library:

- `tests/caption.sh`, new: 10 of 10 steps right, among them growing without round corners and shrinking again. With release 6 nine of them fail.
- `tests/hang.sh`, new, runs `tests/wine-hangtest.c` without and with strips: 400 of 400 windows in 33 s and 37 s, with release 6 33 s and 38 s.
- 72 menus of `tests/wine-menutest.c`: the same windows as with release 6. `tests/focus.sh` 3 of 3.
- The client at its login window uses as much CPU time as before (0.2 s in 20 s). `tests/restart.sh` 8 of 8.
