#!/bin/bash
# The launcher's update safety, offline, in the bare Arch image:
#   1. an update that can't start goes back to the old version
#   2. an update that starts keeps the old one only until it is running
#   3. a download that died is shown as failed, not stuck on "Downloading"
#   4. one still running is shown as downloading, however long it takes
#   5. one that dies while the Menu list is open changes to failed there
# Package first with a release version: VERSION=v0.35.0-deck50 deck/package.sh
# usage: update-rollback.sh OUTDIR
set -e
out=$(realpath "$1")
here=$(cd "$(dirname "$0")" && pwd)
pkg=$here/../../dist/dcss-deck
new=v0.35.0-deck99
data=$out/home/.local/share/dcss-deck
games=$out/games
fail=0

printf 'wait 4000\nshot /out/%s\nwait 300\nquit\n' title.png > "$out/title.pad"

setup() {
    rm -rf "${out:?}/home" "$games"
    mkdir -p "$data" "$games"
    cp "$here/pkg-init.txt" "$data/init.txt"
    touch "$data/controls-seen.txt"
    cp -a "$pkg" "$games/dcss-deck"
}
run() { # screenshot name
    sed "s|/out/[^ ]*|/out/$1|" "$out/title.pad" > "$out/run.pad"
    docker run --rm --network none -u "$(id -u):$(id -g)" -v "$out:/out" \
      -v "$out/run.pad:/script.pad:ro" \
      -e HOME=/out/home -e CRAWL_GAMEPAD_SCRIPT=/script.pad \
      -e SDL_AUDIODRIVER=dummy dcss-deck-archtest \
      timeout 60 xvfb-run -s "-screen 0 1280x800x24" \
      /out/games/dcss-deck/dcss-deck.sh >> "$out/log.txt" 2>&1 || true
}
check() { # description, test command...
    local what=$1; shift
    if "$@"; then echo "ok   $what"; else echo "FAIL $what"; fail=1; fi
}
version() { cat "$games/dcss-deck/VERSION.txt"; }
: > "$out/log.txt"

echo "1. update that can't start"
setup
cp -a "$pkg" "$games/dcss-deck.new"
echo "$new" > "$games/dcss-deck.new/VERSION.txt"
printf '#!/bin/sh\nexit 1\n' > "$games/dcss-deck.new/crawl"
run 1a-broken.png
check "swapped in" test "$(version)" = "$new"
check "old version kept" test -d "$games/dcss-deck.old"
check "marked as trying" test "$(cat "$data/update-trial.txt")" = trying
run 1b-rolled-back.png
check "back on the old version" test "$(version)" = v0.35.0-deck50
check "no copies left" test "$(ls "$games")" = dcss-deck
check "update shown as failed" \
    test "$(cat "$data/update-status.txt")" = "failed $new"
check "trial cleared" test ! -e "$data/update-trial.txt"

echo "2. update that starts"
setup
cp -a "$pkg" "$games/dcss-deck.new"
echo "$new" > "$games/dcss-deck.new/VERSION.txt"
run 2a-updated.png
check "on the new version" test "$(version)" = "$new"
check "starting cleared the trial" test ! -e "$data/update-trial.txt"
check "old version kept for now" test -d "$games/dcss-deck.old"
run 2b-again.png
check "still on the new version" test "$(version)" = "$new"
check "old version removed" test "$(ls "$games")" = dcss-deck

echo "3. download that died"
setup
echo "$new" > "$data/latest-release.txt"
echo "downloading $new" > "$data/update-status.txt"
touch -d '1 minute ago' "$data/update-status.txt"
echo 999999 > "$data/update.pid"
# The test character skips the title screen; the entry is in the Menu list.
printf 'wait 4000\ntap start\nwait 1500\nshot /out/%s\nwait 300\nquit\n' \
    3-stale-download.png > "$out/title.pad"
run 3-stale-download.png
echo "   see $out/3-stale-download.png: the entry should say the update failed"

echo "4. download still running"
setup
echo "$new" > "$data/latest-release.txt"
echo "downloading $new" > "$data/update-status.txt"
touch -d '1 minute ago' "$data/update-status.txt"
# A stand-in for update.sh that stays busy, with its id where the real one
# saves it.
mkdir -p "$out/fake"
printf '#!/bin/sh\nsleep 120\n' > "$out/fake/update.sh"
chmod +x "$out/fake/update.sh"
printf 'wait 4000\ntap start\nwait 1500\nshot /out/4-live-download.png\nwait 300\nquit\n' \
    > "$out/run.pad"
docker run --rm --network none -u "$(id -u):$(id -g)" -v "$out:/out" \
  -v "$out/run.pad:/script.pad:ro" \
  -e HOME=/out/home -e CRAWL_GAMEPAD_SCRIPT=/script.pad \
  -e SDL_AUDIODRIVER=dummy dcss-deck-archtest \
  bash -c '/out/fake/update.sh & echo $! > /out/home/.local/share/dcss-deck/update.pid
           timeout 60 xvfb-run -s "-screen 0 1280x800x24" \
             /out/games/dcss-deck/dcss-deck.sh' >> "$out/log.txt" 2>&1 || true
echo "   see $out/4-live-download.png: the entry should say Downloading"

echo "5. download dies with the list open"
setup
echo "$new" > "$data/latest-release.txt"
echo "downloading $new" > "$data/update-status.txt"
touch -d '1 minute ago' "$data/update-status.txt"
printf '#!/bin/sh\nsleep 20\n' > "$out/fake/update.sh"
printf 'wait 4000\ntap start\nwait 1500\nshot /out/5a-open.png\nwait 22000\nshot /out/5b-died.png\nwait 300\nquit\n' \
    > "$out/run.pad"
docker run --rm --network none -u "$(id -u):$(id -g)" -v "$out:/out" \
  -v "$out/run.pad:/script.pad:ro" \
  -e HOME=/out/home -e CRAWL_GAMEPAD_SCRIPT=/script.pad \
  -e SDL_AUDIODRIVER=dummy dcss-deck-archtest \
  bash -c '/out/fake/update.sh & echo $! > /out/home/.local/share/dcss-deck/update.pid
           timeout 60 xvfb-run -s "-screen 0 1280x800x24" \
             /out/games/dcss-deck/dcss-deck.sh' >> "$out/log.txt" 2>&1 || true
echo "   see $out/5a-open.png (Downloading) and $out/5b-died.png (failed)"

exit $fail
