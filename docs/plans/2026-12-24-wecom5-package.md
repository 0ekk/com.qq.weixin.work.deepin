# WeCom 5 package on the self-built Wine

Date: 2026-12-24. Status: done, installed and confirmed by the user. Wine itself: see
`2026-12-24-wine-ci-build.md`.

## Problem

WeCom needs a Windows prefix with certain runtimes, fonts and registry settings. A ready-made prefix ("template") in the package cannot be rebuilt from sources, and
it contains what a prefix collects on the machine where it was made: computer name, printers, devices and a machine
ID that every user then shares.

## Design

1. **No template.** On the first start the launcher creates the prefix with our Wine (`wineboot --init`) and imports one
   settings file. Every user gets an own machine ID.
2. **WeCom client**: extracted from Tencent's installer when the package is built on the user's machine, checked by
   SHA-256.
3. **Microsoft files**: `riched20.dll` 5.30.23.1200 and `msls31.dll` (chat input) are downloaded. The Visual C++ runtimes, `ucrtbase`
   and `d3dcompiler_47` come from the WeCom client. They go into the Windows system directories, and `DllOverrides` make Wine
   prefer Microsoft's versions; without that Wine takes its own incomplete ones even when a program has a copy next to it.
4. **Fonts**: from the distribution's packages (Source Han Sans CN and Serif CN), not bundled. Documents use Microsoft's fonts
   when the system has them, otherwise Liberation and Carlito, which have the same widths.
5. **Our fixes**: faults of Wine are fixed in the patches. These stay outside Wine:
   - Screen sharing: the preloaded shim.
   - Font weight: `FREETYPE_PROPERTIES=cff:no-stem-darkening=0`. FreeType draws Source Han Sans too thin at small sizes.
   - Font names: the UI and the chat input use Source Han Sans; pages and WeCom Docs keep the fonts a document asks for.
     SimSun maps to the list ["AA Page Song", "Source Han Sans CN"], and "AA Page Song" is itself replaced by Source Han
     Serif CN. GDI (chat input) skips a target that is a replacement and takes sans, DirectWrite (pages) accepts it and
     takes serif. Wine reads the names in alphabetical order, so the helper has to sort first.

## Open points

- Microsoft no longer offers the installer that contains `riched20.dll` 3.0 (`InstMsiA.exe`). The remaining known source is
  archive.org, the one winetricks uses.
- Chromium 107 has a cursor position bug on scaled screens. It is not patched until a test at 200 % shows the need.

## Implementation record

### 2026-12-24, prefix prototype

A new prefix was made with the Wine from Actions in 16 seconds. With the settings file, the two Microsoft DLLs and the
Source Han fonts, WeCom 5.0.13.8035 started on a virtual screen and showed the login QR code.

Font mapping: 16 common fonts were checked through WeCom's `skia.dll`; SimSun renders as Source Han Sans through GDI.

### 2026-12-24, riched20 and our own launcher

Wine's own `riched20` is not good enough. With Arial or Tahoma it draws Chinese as boxes, because it has no font fallback,
and it draws nothing for `EM_FORMATRANGE`. Microsoft's 3.0 passes both, so the two DLLs stay.

The launcher `wine-wecom` was written from scratch. Decisions:

- The client directory stays in the package and is linked into the prefix, read-only. This saves 1.9 GB per user.
  In the test copy WeCom had only written `courgette.log` there.
- One lock per session: a second start hands over to the running client and leaves the prefix alone.
- `FontLink\SystemLink` names Source Han Sans for the usual Latin fonts, see the entry on code messages below.
- The settings are imported again only when the settings file, the DLLs or the desktop's DPI change.
- Wine updates the prefix when the time of `wine.inf` changes. The launcher does this itself, with Mono and Gecko disabled, so no
  dialog appears.
- `zh_CN.UTF-8` is used when it is installed, otherwise the user's locale.

Tested on a virtual screen (Xvfb, package directory mounted read-only): the first start shows the login window after 20 s,
the second after 4 s, a start after a changed `wine.inf` after 17 s. A second start while WeCom runs exits with 0 and
starts no second client.
### 2026-12-24, client from Tencent's installer

`extract-client.sh` unpacks the installer (an NSIS archive, SHA-256 `af4b1b25…4195`) with 7-Zip and never runs it. It
unpacks the four inner zip files where the installer would and moves WeMail's spare resources to `mailbak`, which the launcher
links into the user's AppData.

`patch-client.py` changes 9 bytes of `libcef.dll`. The patched Wine shares one copy of this file between all CEF processes,
which saves about 170 MB each. V8 in Chromium 107 aborts on the page protection this leads to; later V8 versions accept it.
Tested by starting `WXWorkWeb.exe` alone: Tencent's file works without sharing and dies at once with sharing, the patched file
works with sharing. The script looks for the instructions and stops the build unless it finds exactly one place.
Replaced on 2026-12-25, see "no changes to WeCom's files" below. The page protection is a fault of Wine and does not depend on sharing.

WeCom downloads new versions into its AppData (900 MB) and would install them over the program directory. That directory belongs to
the package here, so the launcher puts a file in place of the download directory. New versions come with the package.

`InstMsiA.exe` (SHA-256 `536e4c83…563a`, archive.org) contains `riched20.dll` and `msls31.dll`.

### 2026-12-24, first login on the real desktop: Chinese in code messages

The login worked, but Chinese in code messages was unreadable. Cause: without `FontLink\SystemLink` entries that tell GDI to
take Chinese from Source Han Sans when a program asks for a Latin font, GDI drew boxes for Chinese in Courier New. Fixed in `settings.reg`, also for the free replacement fonts.
Consolas and Cascadia Code now map to Liberation Mono instead of a proportional font.

Reproduced and checked in a copy of the prefix, later confirmed in WeCom.

### 2026-12-24, second login test: meetings, mail, documents, menus

Reported by the user: meetings could not be created or joined, mail and documents did not open, the workbench was sometimes blank until
the window was moved, the menus above the chat input opened but their entries could not be clicked, and files downloaded from the drive were
missing.

What the prefix lacked:

- **Runtimes.** All programs used Wine's own `msvcp140`, `concrt140`, `vcruntime140`, `ucrtbase` and `d3dcompiler_47`. The statement in
  the first design that WeCom needs no further runtimes was wrong.
  Verified: `wwmapp.exe` (meetings) aborted on start in `concrt140.dll` before and keeps running now, and WXWork, CEF, mail, Flutter and
  meetings now load Microsoft's versions.
- `WeMeetDir` in WeCom's registry key, which tells it where the meeting program is.
- DPI awareness for `WeMail.exe`, `FlutterPlugins.exe` and `wwmapp.exe`, and `TrackDesktopDpi` = 0.
- The two mail patches that keep a hidden 1x1 window from taking the focus. `patch-client.py` made them until 2026-12-25.

The missing drive files
came from the test setup: the sandbox stored them in a directory that the file manager outside did not see.

### 2026-12-24, third login test

Meetings, mail and documents work. Three reports were left:

- **Entries of the menus above the chat input could not be clicked.** A fault in Wine's X11 driver, see "input shape of menus" in
  `2026-12-24-wine-ci-build.md`.
- **The tab of a workbench plug-in appears late.** Not explained yet. To be watched with the next build.
- **Files named `….com.tencent.wedrive.size` and so on appear next to downloads.** The drive stores its data in NTFS streams. Wine has none and makes
  ordinary files. `wecom-streams.c`, linked into the shim, puts a dot in front of these names, so they count as hidden for
  Windows programs and for file managers. Files from before get the dot when the drive next uses them. The data itself is
  kept, because the drive may use it to recognize a downloaded file. Known limit: when a file is renamed, its hidden files keep the old name, as the
  visible ones did before.
  Verified with `tests/streams.c`: create, read, overwrite, attributes, delete, conversion of an old file, and that other names with a colon
  are left alone. Later confirmed in WeCom. Done by Wine itself since 2026-12-25, see "no changes to WeCom's files" below.

### 2026-12-24, fourth login test

- The menus above the chat input work.
- New downloads leave only hidden stream files. The user still saw 29 files from before the change, because the drive had not used them again. They
  were renamed by hand. When stage 5 moves the documents of an earlier version, it has to rename such files too.
- The tab of a workbench plug-in still appears late, and the dialog for choosing a drive file is not drawn completely at first. The tabs are not part
  of the web page: they are a layered window, 28 pixels high, that Wine puts into the frame of the main window and blends with the
  page itself.

Causes, found in a recording of the X11 requests. The strip shows a blended copy of what the body, the window below it, shows there.

1. Tabs: when a window of another process is inside the body (the web page of a plug-in), Wine stops buffering and draws into the
   body directly. Wine renews the strip's copy when the buffer is written or when the top-level window itself has been drawn, but not when a
   child window or the other process has drawn. In the recording the area of the tabs was drawn more than 20 times after the page had
   appeared, and the strip was not redrawn for 25 seconds, until a click.
2. Dialog: `WINE_X11_FIXED_TRANSIENT_ARGB=1`, which the launcher set, gives the body of a fixed dialog an alpha channel. Once Wine draws into
   such a body directly, it writes alpha 0 (`get_no_alpha_mask` in `xrender.c`), so the page is transparent. Such a body also has the same format as the
   frame, so the X server gives it no buffer of its own and drops what is drawn below the strip: the top 28 pixels of the page are lost.
3. The code for the rounded corners in our shim took the new body for a strip while Wine replaced the body's X window, and cut it to the
   shape of the old one.

Decisions:

- Tabs: fix it outside of Wine, in `wecom-caption.c`, linked into the shim. It watches the body with the X damage extension and sends the strip
  an expose event when the pixels below it have changed; Wine then blends the strip again. A change in Wine would have needed a message between
  processes for each drawing operation. The code uses XCB on a connection and a thread of its own, because an error on an Xlib connection would reach
  Wine's error handler and end the program.
- Dialog: the launcher no longer sets `WINE_X11_FIXED_TRANSIENT_ARGB`. The setting only hides a dialog until its first drawing. Without it Wine does the same
  by the opacity of the window (`sync_window_opacity` in `X11DRV_WindowPosChanged`).
- Corners: a strip has to be at most a third as high as its body, and a visible body is preferred to an old one.

Two versions tried by the user were wrong. The first repaired the tabs only. It also had the fault of point 3, so it sent its events to the dialog's body,
which drew itself about 100 times a second as long as the dialog was open; hence the comparison of the pixels. The second gave a body with an
alpha channel a buffer by `XCompositeRedirectWindow`. The dialog was complete then, but almost transparent. The test had compared colours and not
alpha. That code is gone.

Verified:

- `tests/wine-captiontest.c`, on Xvfb and in a hidden KWin session: 7 of 7 steps right without the alpha channel, and the frame opaque in each step (Xvfb). With
  the alpha channel, 93 % of the frame ends up with alpha 0, with the old shim as well as with the new one.
- Input shape of the menus with the new launcher setting: right in 152 of 152 runs.
- The client without a login: menu, dialog and drop-down react to clicks, the dialog is opaque.
- The user confirmed the tabs and the dialog with the drive files.

Known problem, not caused by this package: the reader window for articles of official accounts (600x720) opens but stays white. WeCom's CEF log shows that the reader gets an empty address: the
third `Invalid URL` line is `http:/?color_scheme=dark` in all 7 windows that got that far, before and after the fix of the freeze in `2026-12-24-wine-ci-build.md`, and no page load
follows. (Two lines `Invalid URL: http:` per window are normal, the old package 4.1.32 has them too.) Other links open in WeCom's browser window (940x650) with content. In `WXWork.exe` the
text `color_scheme` stands next to `ShowIndustryReaderWebView url`, `CheckIndustryUrlSpam error` and `FetchIndustryMpKey error`. Assumption: one of these requests to the server fails;
WeCom's own log is encrypted, so the reason is unknown. On 2026-12-25 the user opened an article with another launcher and prefix as well:
white too, with the same empty address in the log. That rules out our launcher and prefix, but not Wine or the server. It does not hold up the packaging.

### 2026-12-25, the Arch package

Decisions:

- Name `wine-wecom` (chosen by the user; free in the AUR). It conflicts with `deepin-wine-wecom`, because both install the screen sharing service. There is no `replaces`: WeCom 5 opens
  the chat history of the older version, so nobody should get it by a normal system upgrade.
- Everything goes to `/opt/wine-wecom`. The files that were in `runtime/` and `packaging/` moved to the root of the repository, because the AUR accepts no directories.
- WeCom, `InstMsiA.exe` (archive.org) and our Wine are sources with SHA-256 sums. Wine comes from a release of this repository, because Actions artifacts expire after 14 days. The tag
  names the Wine version and a build number (`wine-12.0rc2-1`), so a new WeCom does not need a new Wine.
- `package()` leaves out headers, import libraries and manual pages of Wine (about 100 MB); they only serve to compile programs.
- Binaries are not stripped by makepkg: `strip` could damage the Windows files.
- `fix-comctl32.sh` and `wecom-share-launch` belonged to the package on Deepin Wine and are gone here.

Impact: users of `deepin-wine-wecom` have to switch by hand, back up `~/Documents/WXWork` first and log in again.

- After an update of the prefix the launcher applies our settings again. Each build of the package changes the time of `wine.inf`, so each package upgrade updates the prefix (10 s), and
  that sets `MS Shell Dlg 2` back from Source Han Sans CN to Tahoma. It is the only setting in the registry that was lost; the DLLs stayed.

Verified with the Wine of release `wine-12.0rc2-1` (Actions run 51633039023):

- `makepkg` runs through. With an earlier Wine the installed files were compared with the directory that the user has tested: identical, apart from the shim (other compiler flags) and the parts of
  Wine that were left out.
- From the package directory, read-only, on a virtual screen: login window after 20 s as a new user, after 4 s at the second start and after 18 s with a prefix update, which keeps the font.
- Freeze test 2 of 2, caption test 7 of 7, menu test: 120 of 120 menus appear and 60 of 60 have the right input shape in the two variants that had failed.

Installed with pacman on 2026-12-25: it replaced `deepin-wine-wecom`, and the login worked. The screen sharing helper delivered frames of both screens. The first session then
hung because of a fault in wineserver, see "calls into a process that ends" in `2026-12-24-wine-ci-build.md`. Release 2 of the package has the fixed Wine;
the user confirmed that it works, and screen sharing delivered both screens again. The notification area was not checked separately.

### 2026-12-25, AUR

Published as `wine-wecom` by decision of the user, on the same day as the first installation. The AUR repository holds `PKGBUILD`, `.SRCINFO`, the install script and the local
sources; documentation and Wine patches stay on GitHub.

Limit: `InstMsiA.exe` comes from web.archive.org only, which answered 1 of 9 test requests with error 503. The address names the snapshot itself, which saves a redirect. The file must not be
published here, because it belongs to Microsoft. The README tells users to try again.

Verified: a build from the files of the AUR repository with all sources downloaded again has the same content as the installed package that the user confirmed.

### 2026-12-25, input methods in web pages

Reported: the candidate window stayed in the upper left corner of WeCom Docs. The start script had passed `--disable-features=TSFImeSupport` to WeCom, so that Chromium talks to
input methods through IMM32. The option reached `WXWorkWeb.exe`, but this program then sets `--disable-features=AutofillAddressProfileSavePrompt`, and Chromium keeps only the last
one. Its child processes show the list that is in effect: without `TSFImeSupport`.

Decision: `patch-client.py` changes the default of this feature in `libcef.dll` (one byte), and the start script no longer passes the option. Rejected: replacing the text in `WXWorkWeb.exe`, which
would switch the other feature on again; and passing positions on in Wine's own TSF, which is much more code for the same result.

Impact: applies to all web pages of WeCom, also mail. It needs the Wine of release `wine-12.0rc2-3`: with only one of the two changes the candidate window stays in the corner.
Replaced later the same day: Wine now passes the positions on, see "caret position from the Text Services Framework" in `2026-12-24-wine-ci-build.md`, and `libcef.dll` keeps its default.

Verified with `tests/ime.sh`, which types into a page in this `libcef.dll`; see "candidate window in web pages" in `2026-12-24-wine-ci-build.md`. The user confirmed it in WeCom.

### 2026-12-25, starting right after quitting

Found after the installation of release 3: WeCom ran with the new Wine driver, but with the web engine of the copy that had been tested before. The user had opened it one second after quitting.

Cause: WeCom ends within 0.3 s, but Wine needs about 4 s to close, and the first start script keeps `session.lock` until then. A second start took this for a running WeCom and
handed over to the old session. The prefix was not prepared, and after an upgrade files of both packages were in use.

Decision: a start that finds the lock taken looks for WeCom's main process in this prefix. If there is none, it waits for the lock, at most 10 s, and then starts normally. After that time it hands
over as before, so that a helper process that does not end cannot keep WeCom from opening. The processes with `--broker` and `--from-broker` do not count.

Impact: opening WeCom within 4 s after quitting takes that much longer. Two starts at the same time no longer race, because the second one waits until WeCom has appeared.

Verified with `tests/restart.sh`, which starts the client without a login on a separate X server, 0, 1 and 3 s after closing it: before, the old session was used 3 of 3 times, now never. Two
starts at once give one WeCom, and a start while it runs hands over. With a lock that is never released, the start hands over after 10 s.

### 2026-12-25, no changes to WeCom's files

Asked by the user: move the remaining fixes that belong to Wine into the patches. `patch-client.py` searched for certain instructions in `libcef.dll`, `WeMail.exe` and `qwindows.dll` and stopped
the build when it did not find them, so any new version of WeCom could break the package. It is removed, and `wecom-streams.c` with it, which intercepted eight file functions in every process of Wine.

Decision: three changes in Wine, described in "three workarounds replaced" in `2026-12-24-wine-ci-build.md`.

Impact: the package contains WeCom's files as Tencent delivers them, and does not need Python to build. It needs the Wine of release `wine-12.0rc2-5` or later. Package `-6` was only
tried, not published: it hid the drive's data in files with a leading dot, which are still visible when the file manager shows hidden files. Since `-7` the data is in extended attributes, see "streams in
extended attributes" in `2026-12-24-wine-ci-build.md`.

Verified with package `-6`: compared with `-5` only six files differ, `libcef.dll`, `WeMail.exe` and `qwindows.dll` (now identical to the ones in the installer), `libwecomshare.so`, `ntdll.so` and
`winex11.so`. `tests/restart.sh` 8 of 8, also as an upgrade from `-5`. Six first starts with a new data directory each for `-5` and `-6`: all reached the login window, after 17 to 40 s with both.
One earlier first start, with the Wine of `-5`, showed no window within 60 s. It did not happen again and is not explained.

Verified with package `-7`: only `wineserver` and `ntdll.so` differ from `-6`; `tests/restart.sh` 8 of 8 as an upgrade from `-6`. Confirmed in WeCom: mail, web pages, and a download from the drive, whose seven values are in
extended attributes with no other files beside it. Files from earlier versions stay where they are and keep working; the package does not move them.

### 2026-12-26, the preloaded library only shares the screen

The repairs of title strips and corners are in Wine now, see "title strips and corners" in `2026-12-24-wine-ci-build.md`. `wecom-caption.c` and the code for the corners in `wecom-share-shim.c` are gone, and so is the
repair of the sharing toolbar, which Wine 12 does not need (see `2026-12-23-wayland-screen-share.md`). What is left serves the picture of the screen and the position of the pointer.

Impact: needs the Wine of release `wine-12.0rc2-7` or later. The package depends on `libxdamage` instead of `libxcb`.

Verified: screen reads and the pointer position with the helper's test picture are the same as with the library of `-7`.

Verified with package `-8`: compared with `-7` only `winex11.so`, `libwecomshare.so` and a comment in the start script differ; the upgrade test from `-7` passed 8 of 8. Confirmed by the user in WeCom: the tabs of the
workbench, the corners, and the toolbar while sharing the screen in a meeting.
