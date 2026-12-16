#!/bin/bash
# Update an old package from the Menu to the latest GitHub release, then start
# it again and check the launcher swapped it in. Needs the network.
# Package first with: VERSION=v0.35.0-deck0 deck/package.sh
# usage: update-test.sh OUTDIR
set -e
out=$(realpath "$1")
here=$(cd "$(dirname "$0")" && pwd)
rm -rf "${out:?}/home" "${out:?}/games"
mkdir -p "$out/home/.local/share/dcss-deck" "$out/games"
cp "$here/pkg-init.txt" "$out/home/.local/share/dcss-deck/init.txt"
cp -a "$here/../../dist/dcss-deck" "$out/games/dcss-deck"
run() {
    docker run --rm -u $(id -u):$(id -g) -v "$out:/out" \
      -v "$here/$1:/script.pad:ro" \
      -e HOME=/out/home -e CRAWL_GAMEPAD_SCRIPT=/script.pad \
      -e SDL_AUDIODRIVER=dummy dcss-deck-archtest \
      timeout 300 xvfb-run -s "-screen 0 1280x800x24" \
      /out/games/dcss-deck/dcss-deck.sh >> "$out/log.txt" 2>&1
}
: > "$out/log.txt"
run update.pad
echo "after first run: $(cat "$out/home/.local/share/dcss-deck/update-status.txt")"
ls "$out/games"
run update-after.pad
echo "after second run: version $(cat "$out/games/dcss-deck/VERSION.txt")"
ls "$out/games"
