#!/bin/bash
# Run the packaged game in a bare Arch container (a SteamOS stand-in) with a
# gamepad script. The package is mounted read-only; the game writes only to
# HOME. SCREEN=WxH sets the screen size (default 1280x800).
# usage: [KEEP_HOME=1] [FIRST_START=1] [SCREEN=WxH] run-package.sh SCRIPT OUTDIR [INIT_TXT]
set -e
script=$(realpath "$1"); out=$(realpath "$2"); init=${3:-}
here=$(cd "$(dirname "$0")" && pwd)
pkg=$(cd "$here/../../dist/dcss-deck" && pwd)
mkdir -p "$out"
# KEEP_HOME=1 keeps saves and settings from the last run in OUTDIR.
[ -n "${KEEP_HOME:-}" ] || rm -rf "$out/home"
mkdir -p "$out/home/.local/share/dcss-deck"
# Skip the Controls page shown on the first start, unless FIRST_START=1.
[ -n "${FIRST_START:-}" ] || touch "$out/home/.local/share/dcss-deck/controls-seen.txt"
[ -n "$init" ] && cp "$init" "$out/home/.local/share/dcss-deck/init.txt"
docker run --rm -u $(id -u):$(id -g) \
  -v "$pkg:/opt/dcss-deck:ro" -v "$script:/script.pad:ro" -v "$out:/out" \
  -e HOME=/out/home -e CRAWL_GAMEPAD_SCRIPT=/script.pad -e SDL_AUDIODRIVER=dummy -e CRAWL_SOUND_DEBUG=1 -e CRAWL_GAMEPAD_DEBUG=1 \
  dcss-deck-archtest \
  timeout 120 xvfb-run -s "-screen 0 ${SCREEN:-1280x800}x24" /opt/dcss-deck/dcss-deck.sh \
  > "$out/log.txt" 2>&1; echo "exit $?" >> "$out/log.txt"
