# DCSS for Steam Deck

[Dungeon Crawl Stone Soup](https://github.com/crawl/crawl) 0.35.0 (tiles) with
built-in controller support and sound effects, packaged to run natively on
SteamOS.

Every command is on the controller. What a button does depends on the screen:
on the map A uses stairs and picks up items, in a menu it chooses, in a
yes/no question it picks the highlighted answer. Hold L2 or R2 for two more
sets of commands. Button hints show at the bottom of the screen.

## Install

1. On the Deck, switch to Desktop Mode and open Konsole.
2. Paste this and press Enter:

   ```
   mkdir -p ~/Games && cd ~/Games && curl -L https://github.com/knoxstreetsoftware/dcss-steamdeck/releases/latest/download/dcss-deck-linux-x86_64.tar.gz | tar xz && ./dcss-deck/install.sh
   ```

3. In Steam, go to Games > Add a Non-Steam Game, tick DCSS for Steam Deck and
   click Add Selected Programs.
4. Back in Gaming Mode, it's in your library under Non-Steam.

To update, run the same command again. Saves are kept.

Leave the controller layout in Steam on its default (Gamepad). The full
controls are in [deck/package/README.txt](deck/package/README.txt), which
also ships in the download.

It also runs on other x86_64 Linux systems with glibc 2.29 or newer.

## Build

Needs Docker. Everything compiles inside Valve's Steam Runtime 3 (sniper)
SDK image, so nothing from the build machine ends up in the binary.

    git clone --recurse-submodules https://github.com/knoxstreetsoftware/dcss-steamdeck
    deck/build.sh          # SDL2, SDL2_image, SDL2_mixer (static, first run), then the game
    deck/build.sh clean    # full rebuild, after changing build flags
    deck/package.sh        # dist/dcss-deck/ and dist/dcss-deck-<version>-linux-x86_64.tar.gz

The build defines `STEAM_DECK`, which changes option defaults (full screen,
16pt text, 1.25x tiles, 5 message lines, sound effects on) and sets the save
folder to `~/.local/share/dcss-deck/`.

## Release

Push a tag starting with `v`, for example `v0.35.0-deck1`. The Release
workflow builds in the same SDK image, runs the unit tests and attaches the
tarball to a GitHub release.

## Test

    deck/test/unit.sh                                  # button layout unit tests
    deck/test/run.sh SCRIPT OUTDIR [crawl args]        # source tree, Steam Runtime + Xvfb
    deck/test/run-package.sh SCRIPT OUTDIR [init.txt]  # dist/ package, bare Arch + Xvfb

`run-package.sh` needs the image from `deck/test/arch.Dockerfile`:

    docker build -t dcss-deck-archtest -f deck/test/arch.Dockerfile deck/test

The `.pad` scripts drive an SDL virtual gamepad and take screenshots. See the
top of `crawl-ref/source/gamepad-test.cc` for the commands. The hook is off
unless `CRAWL_GAMEPAD_SCRIPT` is set. `CRAWL_GAMEPAD_DEBUG=1` logs controllers
as they connect, and `CRAWL_SOUND_DEBUG=1` logs each sound played.

## Where the code is

All in `crawl-ref/source/`:

- `gamepad-map.{h,cc}`: the layout. Every button on every screen, and the
  legend text. No SDL or game state, so it's unit tested.
- `gamepad.{h,cc}`: reads SDL game controllers, works out what's on screen
  (map, aiming, menu, yes/no, typing), handles sticks, d-pad diagonals,
  hold-to-walk and repeats, and turns it all into key presses.
- `windowmanager-sdl.cc`: controller events go through `wait_event`.
- `main.cc`: the Menu-button command list (`CMD_DECK_MENU`, also F2) and the
  Controls screen.
- `tilesdl.cc`, `ui.cc`: draw the button legend.
- `menu.{h,cc}`: track which menu is on top.
- `player-stats.cc`, `item-use.cc`: menus for the stat choice on level-up and
  the item swap prompt, which only took letters.
- `initfile.cc`: Deck option defaults, and finds `init.txt` in a `~/` save dir.
- `sound.cc`: keeps loaded sounds, so a new sound no longer cuts off the one
  before.
- `dat/sound/`, `dat/defaults/deck_sounds.txt`: the
  [crawl-sounds](https://github.com/nerdcorenet/crawl-sounds) pack (CC0).

## License

DCSS is under the GNU GPL v2 or later (see [LICENSE](LICENSE)), and so are
the changes here. The sound effects are CC0.
