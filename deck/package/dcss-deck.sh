#!/bin/sh
# Start DCSS for Steam Deck. Saves and options live in
# ~/.local/share/dcss-deck/ (put an init.txt there to change options).
here=$(dirname "$(readlink -f "$0")")
data=$HOME/.local/share/dcss-deck

# Swap in an update that update.sh finished downloading. It only creates
# <folder>.new once the download is complete. Saves aren't in this folder.
if [ -f "$here.new/dcss-deck.sh" ]; then
    rm -rf "$here.old"
    if mv "$here" "$here.old"; then
        if mv "$here.new" "$here"; then
            rm -rf "$here.old"
            rm -f "$data/update-status.txt"
            exec "$here/dcss-deck.sh" "$@"
        fi
        mv "$here.old" "$here"
    fi
fi

cd "$here" || exit 1
# Give the game its library art in Steam, once Steam knows about it.
if command -v python3 > /dev/null; then
    python3 -I ./steam-art.py > /dev/null 2>&1 &
fi
# Note the newest release, for the game to mention. Wait up to 2 seconds so
# it can show this start; a slow or missing network never delays it more.
if command -v curl > /dev/null; then
    (
        url=$(curl -fsS -m 10 -o /dev/null -w '%{redirect_url}' \
            https://github.com/knoxstreetsoftware/dcss-steamdeck/releases/latest)
        tag=${url##*/tag/}
        case $tag in
            v[0-9]*) mkdir -p "$data" && echo "$tag" > "$data/latest-release.txt" ;;
        esac
    ) > /dev/null 2>&1 &
    check=$!
    i=0
    while [ $i -lt 20 ] && kill -0 $check 2> /dev/null; do
        sleep 0.1
        i=$((i + 1))
    done
fi
exec ./crawl "$@"
