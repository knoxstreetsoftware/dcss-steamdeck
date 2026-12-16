#!/bin/sh
# Download a release next to this folder, as <folder>.new. dcss-deck.sh swaps
# it in at the next start. The game runs this from its Menu button's list.
# Progress goes to ~/.local/share/dcss-deck/update-status.txt.
# usage: update.sh TAG
tag=$1
case $tag in
    v[0-9]*) ;;
    *) exit 1 ;;
esac
here=$(dirname "$(readlink -f "$0")")
data=$HOME/.local/share/dcss-deck
status=$data/update-status.txt
part=$here.part
mkdir -p "$data"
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
    exit 0
fi
rm -rf "$part"
echo "failed $tag" > "$status"
exit 1
