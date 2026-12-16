#!/bin/bash
# Close the packaged game with SIGTERM mid-game, as Steam's Exit Game does,
# then start it again and screenshot the resumed game.
# usage: term-save.sh OUTDIR
set -euo pipefail
out=$(realpath -m "$1")
here=$(cd "$(dirname "$0")" && pwd)
pkg=$(cd "$here/../../dist/dcss-deck" && pwd)
saves=$out/home/.local/share/dcss-deck
rm -rf "$out"; mkdir -p "$saves"
cp "$here/pkg-init.txt" "$saves/init.txt"

run() { # name script
    docker run -d --name "$1" -u "$(id -u):$(id -g)" \
        -v "$pkg:/opt/dcss-deck:ro" -v "$here/$2:/script.pad:ro" -v "$out:/out" \
        -e HOME=/out/home -e CRAWL_GAMEPAD_SCRIPT=/script.pad \
        -e SDL_AUDIODRIVER=dummy \
        dcss-deck-archtest xvfb-run -s "-screen 0 1280x800x24" \
        /opt/dcss-deck/dcss-deck.sh > /dev/null
}

run dcss-term term-save.pad
sleep 20
docker exec dcss-term pkill -TERM -x crawl
sleep 5
status=$(docker inspect -f '{{.State.Status}}' dcss-term)
docker logs dcss-term > "$out/term-log.txt" 2>&1
docker rm -f dcss-term > /dev/null
echo "after SIGTERM: $status"
ls "$saves/morgue"/crash-* 2>/dev/null && { echo "FAIL: crash report"; exit 1; }

run dcss-resume resume.pad
docker wait dcss-resume > /dev/null
docker logs dcss-resume > "$out/resume-log.txt" 2>&1
docker rm -f dcss-resume > /dev/null
ls "$out"/*.png
