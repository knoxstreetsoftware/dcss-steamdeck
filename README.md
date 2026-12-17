# DCSS for Steam Deck

[Dungeon Crawl Stone Soup](https://github.com/crawl/crawl) 0.35.0 (tiles),
made to play on the Steam Deck with its own controls. Runs natively on
SteamOS: no Proton, and no controller layout to set up in Steam.

## What's different from regular DCSS

**Every command on the controller**

- What a button does depends on the screen. On the map A uses stairs, shops
  and items on the floor; in a menu it chooses; in a question it answers yes.
- Hold L2 for items (drink, read, equip, drop) or R2 for info (skills,
  character, messages).
- Find all (R2 + View) lists every item, shop and staircase you've seen,
  nearest first. Select one to travel there.
- L2 + Up/Down take the stairs you're on, or travel to the nearest ones.
- Hints along the bottom show what each button does right now.
- Menus, item screens and questions show the Deck's buttons in place of
  keyboard keys: "A Take off  X Drop", "B exit", "(A yes, B no)".

**Moving**

- Tilt the stick a little to aim: arrows around your character show the
  direction, so diagonal steps are easy. Push further to step.
- Hold to keep walking. You stop when an enemy comes into view.
- Two d-pad directions together make a diagonal.

**Sidebar and menus**

- View (❐) moves a highlight over the inventory, spells and other tabs.
  A uses what's highlighted, X drops it, Y describes it, L1/R1 change tab.
- On an item's screen, A, X and Y do its actions: wear, take off, drink,
  drop.
- Menu (≡) opens a list of every other command, with icons. Commands with no
  button of their own come first.
- Typing prompts: A to enter, B to cancel, X for the on-screen keyboard.
- The Menu list also sets when auto-fight stops and how fast explore moves.
- The controls show once, on your first game.

**Sized for the Deck**

- Full screen, with bigger text, tiles and icons for the 7-inch screen. On a
  monitor or TV everything scales up.
- Sound effects on, from the crawl-sounds pack.

**At home on SteamOS**

- One command to install. The game adds its library art and icon to Steam.
- Updates in the game: check from the title screen or the Menu list, and it
  downloads while you play. Saves are kept. If the new version doesn't
  start, the next start goes back to the old one.
- Exit Game from Steam saves your game.
- Opens straight to the title screen, which shows the version.

## Install

1. On the Deck, switch to Desktop Mode and open Konsole.
2. Paste this and press Enter:

   ```
   mkdir -p ~/Games && cd ~/Games && curl -L https://github.com/knoxstreetsoftware/dcss-steamdeck/releases/latest/download/dcss-deck-linux-x86_64.tar.gz | tar xz && ./dcss-deck/install.sh
   ```

3. In Steam, go to Games > Add a Non-Steam Game, tick DCSS for Steam Deck and
   click Add Selected Programs.
4. Back in Gaming Mode, it's in your library under Non-Steam.

To update, select Check for updates on the title screen, or "Update to ..."
in the Menu (≡) list when the game says a new version is out. Saves are kept.
Coming from v0.35.0-deck1, run the install command again once.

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
    deck/test/update-rollback.sh OUTDIR                # update swap, rollback, stale download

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
- `deck-update.{h,cc}`: the version shown in game, and updating (runs
  `deck/package/update.sh`).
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
