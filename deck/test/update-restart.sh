#!/bin/bash
# Update an old package to the latest GitHub release from the Menu list,
# restart from the list, then start once more to see the save continue.
# Needs the network. Package first with: VERSION=v0.35.0-deck7 deck/package.sh
# usage: update-restart.sh OUTDIR
set -e
out=$(realpath "$1")
here=$(cd "$(dirname "$0")" && pwd)
rm -rf "${out:?}/home" "${out:?}/games"
mkdir -p "$out/home/.local/share/dcss-deck" "$out/games"
cp "$here/pkg-init.txt" "$out/home/.local/share/dcss-deck/init.txt"
touch "$out/home/.local/share/dcss-deck/controls-seen.txt"
cp -a "$here/../../dist/dcss-deck" "$out/games/dcss-deck"
run() {
    docker run --rm -u $(id -u):$(id -g) -v "$out:/out" \
      -v "$here/$1:/script.pad:ro" \
      -e HOME=/out/home -e CRAWL_GAMEPAD_SCRIPT=/script.pad \
      -e SDL_AUDIODRIVER=dummy dcss-deck-archtest \
      timeout "$2" xvfb-run -s "-screen 0 1280x800x24" \
      /out/games/dcss-deck/dcss-deck.sh >> "$out/log.txt" 2>&1 || true
}
: > "$out/log.txt"
# The restarted game has no script; the timeout ends it.
run update-restart.pad 110
echo "after restart: version $(cat "$out/games/dcss-deck/VERSION.txt")"
ls "$out/games" "$out/home/.local/share/dcss-deck/saves"
run update-after.pad 60
