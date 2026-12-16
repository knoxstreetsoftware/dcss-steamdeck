Dungeon Crawl Stone Soup 0.35.0 for Steam Deck: tiles, controller support and sound effects.

Install: in Desktop Mode, open Konsole and paste:

```
mkdir -p ~/Games && cd ~/Games && curl -L https://github.com/knoxstreetsoftware/dcss-steamdeck/releases/latest/download/dcss-deck-linux-x86_64.tar.gz | tar xz && ./dcss-deck/install.sh
```

Then in Steam, go to Games > Add a Non-Steam Game, tick DCSS for Steam Deck and click Add Selected Programs. Controls are in README.txt in the download.

## What's new

- The update entry shows its progress while the list is open, and when the download is done it says "Update ready: select to restart". Selecting it saves, restarts and starts the new version. Before, you had to quit and start the game again yourself.
- Find all (R2 + View, and in the Menu list) works. Before, it could open an empty search instead.
- Shout and stairs travel (L2 + Up/Down) no longer type keys for you, so nothing else can get in their way.
- In the sidebar, X drops the highlighted item. The item list moved to Menu (≡) there.
- The back buttons have no defaults again. Map them in Steam's controller settings if you want them.

Coming from v0.35.0-deck1? Run the install command once more. From deck2 or later, select "Update to v0.35.0-deck9" in the Menu list.
