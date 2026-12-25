#!/bin/sh

prefix="$HOME/.deepinwine/Deepin-WXWork/drive_c/windows/winsxs"

amd="$prefix/amd64_microsoft.windows.common-controls_6595b64144ccf1df_6.0.2600.2982_none_deadbeef/comctl32.dll"
x86="$prefix/x86_microsoft.windows.common-controls_6595b64144ccf1df_6.0.2600.2982_none_deadbeef/comctl32.dll"

mv "$amd" "$amd.empty"
mv "$x86" "$x86.empty"

ln -s ../../system32/comctl32.dll "$amd"
ln -s ../../syswow64/comctl32.dll "$x86"
