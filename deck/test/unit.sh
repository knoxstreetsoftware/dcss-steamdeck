#!/bin/bash
# Unit tests for the gamepad layout (gamepad-map.cc), built on their own
# so they don't disturb the game's objects. Runs in the Steam Runtime SDK
# image, or directly when already inside it (as in CI).
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
run='
    out=$(mktemp -d)
    flags="-std=c++17 -O0 -I. -Iutil -Icatch2-tests -isystem contrib/install/x86_64-linux-gnu/include"
    g++ $flags -c gamepad-map.cc -o $out/gamepad-map.o
    g++ $flags -c catch2-tests/test_gamepad-map.cc -o $out/test.o
    g++ $flags -c catch2-tests/catch_amalgamated.cc -o $out/catch.o
    g++ $out/gamepad-map.o $out/test.o $out/catch.o -o $out/tests
    $out/tests "[gamepad]"'
if grep -q steamrt /etc/os-release 2>/dev/null; then
    cd "$repo/crawl-ref/source" && bash -euc "$run"
else
    docker run --rm -u "$(id -u):$(id -g)" -v "$repo:/src" \
        -w /src/crawl-ref/source \
        registry.gitlab.steamos.cloud/steamrt/sniper/sdk:latest bash -euc "$run"
fi
