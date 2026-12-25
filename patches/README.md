# Wine patches

Applied in the order of their numbers to Wine 12.0-rc2 (commit in `ci/prepare-source.sh`). `libx11/` holds a patch for the private libX11.

Most of them were taken over from an existing LGPL patch set; they are maintained here since 2026-12-25. Licence: LGPL-2.1-or-later for Wine, see `licenses/` for both
texts.

Changed since then:

| Patch | Change |
| --- | --- |
| 0002 | The input method gets the position of the candidate window also when it draws the typed letters itself (`X11DRV_SetIMECandidateWindow`) |
| 0002 | Programs that use the Text Services Framework, such as Chromium, pass on where the caret is (`update_ime_position` in `msctf`) |
| 0012 | The input shape of a frame follows the size and the bounding shape of the windows inside (`sync_frame_input`) |
| 0012 | A popup that becomes managed by its activation gets its frame at once (`data->managed` in `sync_owned_frame`) |
| 0013 | Calls that a process executes for another one end when it ends (`running_apc`, `thread_cancel_calls` in wineserver) |

To change a patch, commit each one in a Wine checkout, edit, and write the file again with `git diff --abbrev=12`.