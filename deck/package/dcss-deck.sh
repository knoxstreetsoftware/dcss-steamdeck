#!/bin/sh
# Start DCSS for Steam Deck. Saves and options live in
# ~/.local/share/dcss-deck/ (put an init.txt there to change options).
here=$(dirname "$(readlink -f "$0")")
cd "$here" || exit 1
# Give the game its library art in Steam, once Steam knows about it.
if command -v python3 > /dev/null; then
    python3 -I ./steam-art.py > /dev/null 2>&1 &
fi
exec ./crawl "$@"
