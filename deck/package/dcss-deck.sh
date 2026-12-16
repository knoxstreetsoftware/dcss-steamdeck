#!/bin/sh
# Start DCSS for Steam Deck. Saves and options live in
# ~/.local/share/dcss-deck/ (put an init.txt there to change options).
here=$(dirname "$(readlink -f "$0")")
cd "$here" || exit 1
exec ./crawl "$@"
