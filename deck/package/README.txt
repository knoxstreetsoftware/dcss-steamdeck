DCSS for Steam Deck

Dungeon Crawl Stone Soup 0.35 (tiles) with built-in controller support
and sound effects. Runs natively on SteamOS. No Proton needed.

Install
1. In Desktop Mode, unpack this folder somewhere, for example ~/Games/dcss-deck.
2. Run install.sh from the folder (double-click it, or run ./install.sh).
3. In Steam, go to Games > Add a Non-Steam Game, tick DCSS for Steam Deck and click Add.
4. Back in Gaming Mode, it's in your library under Non-Steam.

The game adds its library art and icon to Steam the first time you play it.
They show after Steam restarts.

Leave the controller layout in Steam on its default (Gamepad).
The game handles all the buttons itself.

On the title screen: Y for a new random name, X to type one.
The game fills in your last character's name until you change it.

Controls
Left stick or d-pad: move and attack. Hold to keep walking;
it stops when an enemy comes into view.
Tilt the stick a little to aim: arrows around you show the direction.
Push it further to step. This makes diagonal steps easy.
Press two d-pad directions together to move diagonally.
Right stick: look around.

A      Use: stairs, shops, altars, pick up items
B      Rest, or wait a turn if enemies are in view
X      Explore
Y      Fight the nearest enemy
L1     Cast a spell
R1     Fire
View   Sidebar: move a highlight over the inventory and other panels
Menu   Command list: every other command
L3     Map
R3     Look

View is the ❐ button left of the screen, Menu the ≡ button right of it.

Hold L2 for items:
A Drink, B Read, X Evoke, Y Ability, L1 Equip, R1 Unequip,
Up Stairs up, Down Stairs down, Left Drop, Right Pick up, View Travel,
Menu Game menu
Stairs up and down take the stairs you're on, or travel to the nearest.

Hold R2 for info:
A Skills, B Shout, X Overview, Y Messages, L1 Spell library, R1 Next ammo,
Up Character, Down Religion, Left Spells, Right Mutations, View Find all,
Menu Help
Find all lists every item, shop, altar and staircase you've seen, nearest
first. Select one to travel there.

In the sidebar: d-pad or stick to move, A to use (same as tapping),
X to drop, Y to describe, L1/R1 to change tab, Menu for the item list,
B to go back.
In menus: d-pad to move, A to choose, B to go back, L1/R1 to change page.
In yes/no questions, A picks the highlighted answer.
When typing (search, travel, notes): A to enter, B to cancel,
X for the on-screen keyboard.
When aiming: stick to move the target, A to fire, R1/L1 to switch target.
In help: X lists the pages to pick from, B goes back to the contents.

The back buttons (L4, L5, R4, R5) do nothing by default. To use them, open
the controller settings for this game in Steam and map them to any button
above, such as L2 + A to drink.

Updates: when a newer version is out, the game says so when you start it.
Select "Update to ..." in the Menu (≡) button's list, or Check for updates
on the title screen. It downloads while
you play. When it's done, the entry says "Update ready: select to restart":
select it to save and restart into the new version. Saves are kept.
If the new version doesn't start, the next start goes back to the old one.

On a monitor or TV, text and tiles are bigger. Restart the game after
docking or undocking.

Button hints show at the bottom of the screen. Hide them from the Menu button.
The full list is under Menu > Controls, and shows once on your first game.

Also in the Menu list: when auto-fight stops (30, 50, 70 or 80% health)
and explore speed (Normal, Slow, Fast).

Typing
Press Steam + X for the on-screen keyboard.
When a prompt asks you to type, X opens it too.
The touchscreen works as a mouse.

Sound
Sound effects are on. To turn them off, add this line to init.txt:
sounds_on = false

Saves and options
Saved in ~/.local/share/dcss-deck/.
To change options, put an init.txt there. See docs/options_guide.txt.

Keyboard
A keyboard works as in normal DCSS. F2 opens the command list.

License
DCSS is free software under the GNU GPL v2 or later. See LICENSE.txt.
Sound effects: crawl-sounds, CC0. See dat/sound/README.txt.

Source: https://github.com/knoxstreetsoftware/dcss-steamdeck
DCSS: https://github.com/crawl/crawl
