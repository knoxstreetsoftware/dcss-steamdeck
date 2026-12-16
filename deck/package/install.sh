#!/bin/sh
# Add DCSS for Steam Deck to the desktop's application list, so Steam's
# "Add a Non-Steam Game" window lists it. Run from the unpacked folder.
set -e
here=$(dirname "$(readlink -f "$0")")
apps="${XDG_DATA_HOME:-$HOME/.local/share}/applications"
mkdir -p "$apps"
cat > "$apps/dcss-deck.desktop" <<DESKTOP
[Desktop Entry]
Type=Application
Name=DCSS for Steam Deck
Comment=Dungeon Crawl Stone Soup with controller support
Exec="$here/dcss-deck.sh"
Path=$here
Icon=$here/dat/tiles/stone_soup_icon-512x512.png
Terminal=false
Categories=Game;RolePlaying;
DESKTOP
chmod +x "$apps/dcss-deck.desktop"
# If it's already in Steam (a reinstall), give it its art and icon now.
if command -v python3 > /dev/null; then
    python3 -I "$here/steam-art.py" > /dev/null 2>&1 || true
fi
echo "Added DCSS for Steam Deck to your applications."
echo "Next: in Steam, Games > Add a Non-Steam Game, tick it and click Add."
