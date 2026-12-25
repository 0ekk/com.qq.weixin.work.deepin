#!/bin/bash
# Fetch Wine and libX11 and apply patches/.
# Usage: ci/prepare-source.sh NEW_WORK_DIR
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
work=$1
mkdir "$work" "$work/xlib" "$work/dist"
work=$(cd "$work" && pwd)
source=$work/source

commit=a2dbe4e6354dfa797077a08d9674ddd274530a98  # 12.0-rc2

# A commit ID covers the whole content, so any mirror is fine.
git init -q "$source"
git -C "$source" config core.autocrlf false
for remote in ${WINE_REMOTES:-https://github.com/wine-mirror/wine.git https://gitlab.winehq.org/wine/wine.git}; do
  git -C "$source" fetch -q --depth 1 "$remote" "$commit" && break
  echo "::warning::Cannot fetch Wine from $remote"
done
git -C "$source" -c advice.detachedHead=false checkout -q "$commit"

for patch in "$root"/patches/*.patch; do
  git -C "$source" apply --index --whitespace=nowarn "$patch"
done
tree=$(git -C "$source" write-tree)
echo "Patched Wine tree: $tree"

# The LGPL requires offering this next to the binaries.
git -C "$source" archive --format=tar --mtime='2026-01-01 00:00:00 UTC' --prefix=wine-wecom/ "$tree" | zstd -q -T0 -15 -o "$work/dist/wine-source.tar.zst"
# Equal times keep make from regenerating configure.
rm -rf "$source/.git"
find "$source" -exec touch -h -d '2026-01-01 00:00:00 UTC' {} +

# The snapshot service keeps versions that the live archive has replaced.
base=https://snapshot.ubuntu.com/ubuntu/20261220T000000Z/pool/main/libx/libx11
for file in libx11_1.8.13.orig.tar.gz libx11_1.8.13-1ubuntu0.1.diff.gz; do
  curl -fsSL --retry 3 -o "$work/xlib/$file" "$base/$file"
done
(cd "$work/xlib" && sha256sum -c) <<'EOF'
acf0e7cd7541110e6330ecb539441a2d53061f386ec7be6906dfde0de2598470  libx11_1.8.13.orig.tar.gz
33cef8a2f61600704330ded455cc4faa5d1ed71cd461b1c7b10c1b3a390b016f  libx11_1.8.13-1ubuntu0.1.diff.gz
EOF
