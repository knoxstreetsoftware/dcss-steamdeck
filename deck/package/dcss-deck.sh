#!/bin/sh
# Start DCSS for Steam Deck. Saves and options live in
# ~/.local/share/dcss-deck/ (put an init.txt there to change options).
here=$(dirname "$(readlink -f "$0")")
cd "$here" || exit 1
# Give the game its library art in Steam, once Steam knows about it.
if command -v python3 > /dev/null; then
    python3 -I ./steam-art.py > /dev/null 2>&1 &
fi
# Note the newest release, for the game to mention next start. In the
# background, so a slow or missing network never delays the game.
if command -v curl > /dev/null; then
    (
        url=$(curl -fsS -m 10 -o /dev/null -w '%{redirect_url}' \
            https://github.com/knoxstreetsoftware/dcss-steamdeck/releases/latest)
        tag=${url##*/tag/}
        case $tag in
            v[0-9]*) mkdir -p ~/.local/share/dcss-deck &&
                     echo "$tag" > ~/.local/share/dcss-deck/latest-release.txt ;;
        esac
    ) > /dev/null 2>&1 &
fi
exec ./crawl "$@"
