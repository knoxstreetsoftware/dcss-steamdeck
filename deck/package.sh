#!/bin/bash
# Package the Deck build as a folder and a tarball under dist/.
# Run deck/build.sh first.
set -euo pipefail

IMAGE=registry.gitlab.steamos.cloud/steamrt/sniper/sdk:latest
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/.." && pwd)
src=$repo/crawl-ref/source
version=${VERSION:-$(cd "$repo" && git describe --tags --always 2>/dev/null || echo dev)}
name=dcss-deck
out=$repo/dist/$name

[ -x "$src/crawl" ] || { echo "Build first: deck/build.sh" >&2; exit 1; }

rm -rf "$out"
mkdir -p "$out/lib" "$out/dat" "$out/docs" "$out/settings"

cp "$src/crawl" "$out/crawl"
strip "$out/crawl"
cp -r "$src/dat/." "$out/dat/"
# Editor syntax files aren't needed to play.
rm -rf "$out/dat/emacs" "$out/dat/vim"
# The build looks for its fonts at contrib/fonts/ beside the binary.
mkdir -p "$out/contrib/fonts"
cp "$src/contrib/fonts/DejaVuSans.ttf" "$src/contrib/fonts/DejaVuSansMono.ttf" \
   "$out/contrib/fonts/"
cp -r "$repo/crawl-ref/docs/." "$out/docs/"
cp -r "$repo/crawl-ref/settings/." "$out/settings/"
cp "$repo/LICENSE" "$out/LICENSE.txt" 2>/dev/null \
    || cp "$repo/crawl-ref/docs/license/gpl.txt" "$out/LICENSE.txt"

# Libraries the binary needs that SteamOS doesn't promise, taken from the
# same Steam Runtime it was built against. Found through RPATH $ORIGIN/lib.
copy_libs='
    d=/usr/lib/x86_64-linux-gnu
    for l in libfreetype.so.6 libpng16.so.16 libbrotlidec.so.1 \
             libbrotlicommon.so.1 libsqlite3.so.0; do
        cp -L "$d/$l" "$1"/
    done'
if grep -q steamrt /etc/os-release 2>/dev/null; then
    bash -euc "$copy_libs" _ "$out/lib"
else
    docker run --rm -u "$(id -u):$(id -g)" -v "$out/lib:/out" "$IMAGE" \
        bash -euc "$copy_libs" _ /out
fi

cp "$here/package/dcss-deck.sh" "$here/package/install.sh" \
   "$here/package/steam-art.py" "$here/package/update.sh" "$out/"
cp -r "$here/package/art" "$out/art"
cp "$here/package/README.txt" "$out/README.txt"
chmod +x "$out/dcss-deck.sh" "$out/install.sh" "$out/crawl"
echo "$version" > "$out/VERSION.txt"

tarball=$repo/dist/$name-$version-linux-x86_64.tar.gz
tar -C "$repo/dist" -czf "$tarball" "$name"
echo "$tarball"
