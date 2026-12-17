#!/bin/sh
# Start DCSS for Steam Deck. Saves and options live in
# ~/.local/share/dcss-deck/ (put an init.txt there to change options).
here=$(dirname "$(readlink -f "$0")")
data=$HOME/.local/share/dcss-deck
# After an update, says the new version hasn't reached its title screen yet:
# "new" right after the swap, "trying" once it has been started. The game
# deletes it at the title screen.
trial=$data/update-trial.txt

# Swap in an update that update.sh finished downloading. It only creates
# <folder>.new once the download is complete. Saves aren't in this folder.
# The old version stays as <folder>.old until the new one has started.
if [ -f "$here.new/dcss-deck.sh" ]; then
    rm -rf "$here.old"
    if mv "$here" "$here.old"; then
        if mv "$here.new" "$here"; then
            mkdir -p "$data"
            echo new > "$trial"
            rm -f "$data/update-status.txt"
            exec "$here/dcss-deck.sh" "$@"
        fi
        mv "$here.old" "$here"
    fi
fi

if [ -d "$here.old" ]; then
    if [ ! -f "$trial" ]; then
        # The update reached its title screen: the old version can go.
        rm -rf "$here.old"
    elif [ "$(cat "$trial")" = trying ]; then
        # Started once and never reached the title screen: go back to the
        # old version, and say the update failed so it can be tried again.
        rm -rf "$here.bad"
        if mv "$here" "$here.bad"; then
            if mv "$here.old" "$here"; then
                rm -f "$trial"
                tag=$(head -n 1 "$here.bad/VERSION.txt" 2> /dev/null)
                echo "failed $tag" > "$data/update-status.txt"
                rm -rf "$here.bad"
                exec "$here/dcss-deck.sh" "$@"
            fi
            mv "$here.bad" "$here"
        fi
    else
        echo trying > "$trial"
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
    ./update.sh --check > /dev/null 2>&1 &
    check=$!
    i=0
    while [ $i -lt 20 ] && kill -0 $check 2> /dev/null; do
        sleep 0.1
        i=$((i + 1))
    done
fi
exec ./crawl "$@"
