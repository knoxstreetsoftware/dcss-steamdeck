Dungeon Crawl Stone Soup 0.35.0 for Steam Deck: tiles, controller support and sound effects.

Install: in Desktop Mode, open Konsole and paste:

```
mkdir -p ~/Games && cd ~/Games && curl -L https://github.com/knoxstreetsoftware/dcss-steamdeck/releases/latest/download/dcss-deck-linux-x86_64.tar.gz | tar xz && ./dcss-deck/install.sh
```

Then in Steam, go to Games > Add a Non-Steam Game, tick DCSS for Steam Deck and click Add Selected Programs. Controls are in README.txt in the download.

## What's new

- View (❐) now moves a highlight over the sidebar: inventory, spells, commands and the other tabs. A uses what's highlighted, Y describes it, L1/R1 change tab, B goes back. The item list is on X there.
- Holding the stick keeps walking until you let go. Before, you moved twice and stopped. It stops when an enemy comes into view.
- The move arrows are smaller.
- Bigger icons in the sidebar and menus.
- On an item's screen, A, X and Y do its actions, such as wear, take off and drop. The hints show which.
- Questions asked inside a list, such as "Acquire this?", now take A for yes. Before, A answered no.
- Every command in the Menu list has an icon.
- The Menu list starts with Game, then Info, with the commands that have no button first.

Coming from v0.35.0-deck1? Run the install command once more. From deck2 or deck3, select "Update to v0.35.0-deck5" in the Menu list.
