#!/bin/bash
# Build Wine and its private libX11. Runs inside the ci/Dockerfile image, without network.
# Usage: build-wine.sh WORK_DIR (from prepare-source.sh)
set -euo pipefail

work=$1
root=$(dirname "$0")/..
jobs=$(nproc)
# Wine finds its files relative to its own programs, so it runs from any other directory as well.
prefix=/opt/apps/com.qq.wecom.spark/files/wine

mkdir "$work/build" "$work/xlib/build"
cd "$work/build"
CFLAGS='-O2 -g0' CROSSCFLAGS='-O2 -g0' ../source/configure --prefix="$prefix" \
  --enable-archs=i386,x86_64 --disable-tests --with-x --with-wayland --with-opencl
# configure only warns when an optional library is missing; these are needed by WeCom.
for feature in HAVE_LIBXSHAPE HAVE_LINUX_VIDEODEV2_H HAVE_X11_EXTENSIONS_SYNC_H SONAME_LIBCUPS SONAME_LIBDBUS_1 \
    SONAME_LIBV4L2 SONAME_LIBXCOMPOSITE SONAME_LIBXINERAMA SONAME_LIBXRANDR SONAME_LIBXRENDER SONAME_LIBXXF86VM; do
  grep -q "^#define $feature " include/config.h || { echo "::error::Wine was configured without $feature"; exit 1; }
done
make -j "$jobs"
make -j "$jobs" install DESTDIR="$work/install"

cd "$work/xlib"
tar -xf libx11_1.8.13.orig.tar.gz
xsource=$work/xlib/libX11-1.8.13
apply() { patch --batch --fuzz=0 -p1 -d "$xsource"; }
zcat libx11_1.8.13-1ubuntu0.1.diff.gz | apply
sed 's/#.*//' "$xsource/debian/patches/series" | while read -r name _; do
  [ -z "$name" ] || apply < "$xsource/debian/patches/$name"
done
apply < "$root/patches/libx11/pending-callbacks.patch"
cd build
"$xsource/configure" --prefix=/usr --disable-static --disable-specs --disable-docs --disable-devel-docs --enable-ipv6
make -j "$jobs"

mv "$work/install$prefix" "$work/wine"
cp src/.libs/libX11.so.6.4.0 "$work/wine/lib/libX11.so.6"
strip --strip-unneeded "$work/wine/lib/libX11.so.6"
cp -R "$root/licenses" "$work/wine/"

"$work/wine/bin/wine" --version
