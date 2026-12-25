# Wine patches

Applied in the order of their numbers to Wine 12.0-rc2 (commit in `ci/prepare-source.sh`). `libx11/` holds a patch for the private libX11.

Most of them were taken over from an existing LGPL patch set; they are maintained here since 2026-12-25. Licence: LGPL-2.1-or-later for Wine, see `licenses/` for both
texts.

Changed since then:

| Patch | Change |
| --- | --- |
| 0002 | The input method gets the position of the candidate window also when it draws the typed letters itself (`X11DRV_SetIMECandidateWindow`) |
| 0002 | Programs that use the Text Services Framework, such as Chromium, pass on where the caret is (`update_ime_position` in `msctf`) |
| 0003 | NTFS streams, "file:stream", are kept in extended attributes of the file, in the format of Samba (`find_stream` in `ntdll`, `open_stream` and `close_stream` in wineserver) |
| 0005 | A data page that a program makes read-only was writable before, not copy-on-write; V8 checks that (`NtProtectVirtualMemory`, Wine bug 53835) |
| 0012 | The window manager does not get tool windows of one pixel, which would take the focus (`is_window_managed`); a new frame keeps the mark that it must not take the focus (`sync_owned_frame`) |
| 0012 | A title strip is blended again when a child window or another process has drawn below it (`watch_owned_caption`, with libXdamage) |
| 0012 | A title strip has the round corners of its window (`sync_caption_clip`) |
| 0012 | The input shape of a frame follows the size and the bounding shape of the windows inside (`sync_frame_input`) |
| 0012 | A popup that becomes managed by its activation gets its frame at once (`data->managed` in `sync_owned_frame`) |
| 0013 | Calls that a process executes for another one end when it ends (`running_apc`, `thread_cancel_calls` in wineserver) |

To change a patch, commit each one in a Wine checkout, edit, and write the file again with `git diff --abbrev=12`.