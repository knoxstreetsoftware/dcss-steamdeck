#!/bin/sh
# Download a release next to this folder, as <folder>.new. dcss-deck.sh swaps
# it in at the next start. The game runs this from its Menu button's list.
# Progress goes to ~/.local/share/dcss-deck/update-status.txt, and this
# script's process id to update.pid, so the game can tell a download that
# died (power off, sleep, Steam closing it) from one still running.
# With --check, only find the newest release's tag and save it to
# latest-release.txt (the launcher and the game read it).
# usage: update.sh TAG | update.sh --check
tag=$1
here=$(dirname "$(readlink -f "$0")")
data=$HOME/.local/share/dcss-deck

if [ "$tag" = --check ]; then
    url=$(curl -fsS -m 10 -o /dev/null -w '%{redirect_url}' \
        https://github.com/knoxstreetsoftware/dcss-steamdeck/releases/latest)
    latest=${url##*/tag/}
    case $latest in
        v[0-9]*) mkdir -p "$data" && echo "$latest" > "$data/latest-release.txt" ;;
        *) exit 1 ;;
    esac
    exit 0
fi

case $tag in
    v[0-9]*) ;;
    *) exit 1 ;;
esac
status=$data/update-status.txt
part=$here.part
mkdir -p "$data"
echo $$ > "$data/update.pid"
echo "downloading $tag" > "$status"

url=https://github.com/knoxstreetsoftware/dcss-steamdeck/releases/download
if rm -rf "$part" && mkdir -p "$part" &&
   curl -fsSL --retry 2 -m 900 "$url/$tag/dcss-deck-$tag-linux-x86_64.tar.gz" |
       tar xz -C "$part" &&
   [ -x "$part/dcss-deck/crawl" ] && [ -f "$part/dcss-deck/dcss-deck.sh" ] &&
   rm -rf "$here.new" && mv "$part/dcss-deck" "$here.new"
then
    rm -rf "$part"
    echo "ready $tag" > "$status"
    rm -f "$data/update.pid"
    exit 0
fi
rm -rf "$part"
echo "failed $tag" > "$status"
rm -f "$data/update.pid"
exit 1
