#!/bin/bash
# Build DCSS for the Steam Deck in Valve's Steam Runtime 3 (sniper) SDK, so
# the result runs on SteamOS and most Linux desktops.
#
#   deck/build.sh          build SDL if needed, then the game
#   deck/build.sh clean    full rebuild of the game (after changing flags)
#   deck/build.sh deps     rebuild SDL2, SDL2_image and SDL2_mixer only
#
# Runs itself in the SDK's Docker image, or directly when already inside the
# runtime (as in CI).
#
# SDL2, SDL2_image and SDL2_mixer are built from source as static libraries.
# Built that way, SDL loads X11, Wayland, PulseAudio, PipeWire and udev from
# the system at run time, so the package doesn't carry them.
set -euo pipefail

SDL_TAG=release-2.32.10
SDL_IMAGE_TAG=release-2.8.12
SDL_MIXER_TAG=release-2.8.2
IMAGE=registry.gitlab.steamos.cloud/steamrt/sniper/sdk:latest

here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/.." && pwd)
build=$here/build
jobs=${JOBS:-$(nproc)}

inside_runtime() { grep -q steamrt /etc/os-release 2>/dev/null; }

in_runtime() {
    if inside_runtime; then
        (cd "$repo" && bash -euc "$1")
    else
        docker run --rm -u "$(id -u):$(id -g)" -v "$repo:/src" -w /src \
            -e HOME=/tmp "$IMAGE" nice -n 19 bash -euc "$1"
    fi
}

# The repo's path as in_runtime sees it: /src in Docker, itself in CI.
root() { if inside_runtime; then echo "$repo"; else echo /src; fi; }

fetch() { # url tag dir
    if [ ! -d "$3" ]; then
        git -c advice.detachedHead=false clone --quiet --depth 1 \
            --branch "$2" "$1" "$3"
    fi
}

build_deps() {
    mkdir -p "$build/src"
    fetch https://github.com/libsdl-org/SDL.git "$SDL_TAG" "$build/src/SDL"
    fetch https://github.com/libsdl-org/SDL_image.git "$SDL_IMAGE_TAG" \
        "$build/src/SDL_image"
    fetch https://github.com/libsdl-org/SDL_mixer.git "$SDL_MIXER_TAG" \
        "$build/src/SDL_mixer"
    rm -rf "$build/deps" "$build/obj"
    local r; r=$(root)
    in_runtime "
        b=$r/deck/build
        common=(-G 'Unix Makefiles' -DCMAKE_BUILD_TYPE=Release
                -DCMAKE_INSTALL_PREFIX=\$b/deps -DCMAKE_PREFIX_PATH=\$b/deps)
        cmake -S \$b/src/SDL -B \$b/obj/SDL \"\${common[@]}\" \
            -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_STATIC_PIC=ON -DSDL_TEST=OFF \
            > /dev/null 2>&1
        cmake --build \$b/obj/SDL -j $jobs > /dev/null
        cmake --install \$b/obj/SDL > /dev/null

        # PNG only, through the built-in stb decoder: no libpng needed.
        cmake -S \$b/src/SDL_image -B \$b/obj/SDL_image \"\${common[@]}\" \
            -DBUILD_SHARED_LIBS=OFF -DSDL2IMAGE_SAMPLES=OFF \
            -DSDL2IMAGE_DEPS_SHARED=OFF -DSDL2IMAGE_VENDORED=OFF \
            -DSDL2IMAGE_BACKEND_STB=ON -DSDL2IMAGE_AVIF=OFF -DSDL2IMAGE_JXL=OFF \
            -DSDL2IMAGE_TIF=OFF -DSDL2IMAGE_WEBP=OFF -DSDL2IMAGE_JPG=OFF \
            > /dev/null
        cmake --build \$b/obj/SDL_image -j $jobs > /dev/null
        cmake --install \$b/obj/SDL_image > /dev/null

        # WAV, plus Ogg Vorbis and MP3 through built-in decoders.
        cmake -S \$b/src/SDL_mixer -B \$b/obj/SDL_mixer \"\${common[@]}\" \
            -DBUILD_SHARED_LIBS=OFF -DSDL2MIXER_SAMPLES=OFF \
            -DSDL2MIXER_DEPS_SHARED=OFF -DSDL2MIXER_VENDORED=OFF \
            -DSDL2MIXER_VORBIS=STB -DSDL2MIXER_MP3=ON \
            -DSDL2MIXER_MP3_MPG123=OFF -DSDL2MIXER_OPUS=OFF -DSDL2MIXER_FLAC=OFF \
            -DSDL2MIXER_MOD=OFF -DSDL2MIXER_MIDI=OFF -DSDL2MIXER_WAVPACK=OFF \
            -DSDL2MIXER_GME=OFF \
            > /dev/null
        cmake --build \$b/obj/SDL_mixer -j $jobs > /dev/null
        cmake --install \$b/obj/SDL_mixer > /dev/null
    "
}

build_game() {
    local target=${1:-} r; r=$(root)
    # \$\$ORIGIN reaches the linker as \$ORIGIN, so libraries are found in
    # lib/ beside the binary. --disable-new-dtags applies that to the
    # libraries' own dependencies too.
    in_runtime "
        cd $r/crawl-ref/source
        export PKG_CONFIG_PATH=$r/deck/build/deps/lib/pkgconfig
        flags=(TILES=y SOUND=y NO_LUAJIT=y COPY_FONTS=yes EXTRA_FLAGS=-DSTEAM_DECK
               SAVEDIR='~/.local/share/dcss-deck/'
               \"EXTERNAL_LDFLAGS=-Wl,--no-as-needed -ldl -lpthread -lrt -lm -Wl,-rpath,'\\\$\\\$ORIGIN/lib' -Wl,--disable-new-dtags\")
        if [ '$target' = clean ]; then make \"\${flags[@]}\" clean > /dev/null; fi
        # Show only errors, warnings and the link line, but keep make's status.
        make -j $jobs \"\${flags[@]}\" 2>&1 | { grep -E 'error|Error|\*\*\*|Killed|warning:|LINK' || true; }
        test \${PIPESTATUS[0]} -eq 0
    "
}

case "${1:-}" in
    deps)  build_deps ;;
    clean) [ -d "$build/deps" ] || build_deps; build_game clean ;;
    "")    [ -d "$build/deps" ] || build_deps; build_game ;;
    *)     echo "usage: $0 [clean|deps]" >&2; exit 2 ;;
esac
