#!/bin/bash
# Run crawl headless in the Steam Runtime with a gamepad script.
# usage: run.sh SCRIPT OUTDIR [extra crawl args]
set -e
script=$(realpath "$1"); out=$(realpath "$2"); shift 2
mkdir -p "$out"; rm -rf "$out/home"; mkdir -p "$out/home"
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
docker run --rm -u $(id -u):$(id -g) \
  -v "$repo:/src" -v "$script:/script.pad:ro" -v "$out:/out" \
  -e HOME=/out/home -e RC -e CRAWL_GAMEPAD_SCRIPT=/script.pad \
  -e SDL_AUDIODRIVER=dummy -e LIBGL_ALWAYS_SOFTWARE=1 \
  -w /src/crawl-ref/source \
  registry.gitlab.steamos.cloud/steamrt/sniper/sdk:latest \
  timeout 120 xvfb-run -s "-screen 0 1280x800x24" \
  ./crawl -rc /src/deck/test/${RC:-test.rc} -dir /out/home/crawl "$@" > "$out/log.txt" 2>&1; echo "exit $?" >> "$out/log.txt"
