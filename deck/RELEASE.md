Dungeon Crawl Stone Soup 0.35.0 for Steam Deck: tiles, controller support and sound effects.

Install: in Desktop Mode, open Konsole and paste:

```
mkdir -p ~/Games && cd ~/Games && curl -L https://github.com/knoxstreetsoftware/dcss-steamdeck/releases/latest/download/dcss-deck-linux-x86_64.tar.gz | tar xz && ./dcss-deck/install.sh
```

Then in Steam, go to Games > Add a Non-Steam Game, tick DCSS for Steam Deck and click Add Selected Programs. Controls are in README.txt in the download.

## What's new

- Find all: R2 + View lists every item, shop, altar and staircase you've seen, nearest first. Select one to travel there.
- Shout: R2 + B. Wait a turn is still on B when enemies are in view.
- L2 + Up/Down take the stairs you're on, or travel to the nearest ones.
- Back buttons have defaults: L4 Find all, R4 Shout, L5 Stairs up, R5 Stairs down. If they do nothing, map them in Steam's controller settings.
- New in the Menu list: when auto-fight stops (30, 50, 70 or 80% health) and explore speed (Normal, Slow, Fast).
- The controls show once, on your first game.

Coming from v0.35.0-deck1? Run the install command once more. From deck2 or later, select "Update to v0.35.0-deck8" in the Menu list.
