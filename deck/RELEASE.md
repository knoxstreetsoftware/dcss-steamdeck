Dungeon Crawl Stone Soup 0.35.0 for Steam Deck: tiles, controller support and sound effects.

Install: in Desktop Mode, open Konsole and paste:

```
mkdir -p ~/Games && cd ~/Games && curl -L https://github.com/knoxstreetsoftware/dcss-steamdeck/releases/latest/download/dcss-deck-linux-x86_64.tar.gz | tar xz && ./dcss-deck/install.sh
```

Then in Steam, go to Games > Add a Non-Steam Game, tick DCSS for Steam Deck and click Add Selected Programs. Controls are in README.txt in the download.

## What's new

- Yes/no questions open on No when you play with a controller, so A can't say yes by accident.
- If an update fails to start, the game goes back to the version you had the next time you launch it. This starts with the update after deck11.
- A download that stops partway now shows "Update failed" in the Menu list, so you can try again. Before, it stayed on Downloading.

Coming from v0.35.0-deck1? Run the install command once more. From deck2 or later, select "Update to v0.35.0-deck11" in the Menu list.
