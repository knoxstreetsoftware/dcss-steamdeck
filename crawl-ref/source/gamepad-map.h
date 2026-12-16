/**
 * @file
 * @brief Gamepad button layout: which key each button sends on each screen.
 *
 * Pure tables and functions with no SDL or game state, so they can be unit
 * tested. gamepad.cc reads the controller, works out the context and layer,
 * and turns the results into key presses.
**/

#pragma once

#include <string>

namespace gamepad
{

enum class button
{
    a, b, x, y,
    lb, rb,          // shoulders
    lt, rt,          // triggers (analog in SDL, treated as buttons)
    back, start,
    l3, r3,          // stick clicks
    up, down, left, right, // d-pad
    count
};

// What the screen is doing, which decides what the buttons mean.
enum class context
{
    map,        // normal play
    target,     // aiming a spell or missile, or looking around (x)
    levelmap,   // the X overview map
    menu,       // a single-choice menu
    multimenu,  // a menu where several items can be chosen
    popup,      // any other window: descriptions, help, main menu
    prompt,     // typing a line of text or a number
    yesno,      // a yes/no question
    more,       // a --more-- prompt
    panel,      // moving a highlight around the sidebar (View on the map)
    title,      // the title screen: name, game type, saves
    count
};

// Which trigger is held. Only the map uses the trigger layers.
enum layer
{
    LAYER_BASE,
    LAYER_LT,
    LAYER_RT,
    LAYER_COUNT
};

// Results of key_for() that are not plain keys. They are resolved by
// gamepad.cc, which can see game state. All are below every CK_ value.
enum special_key
{
    GP_NONE        = 0,
    GP_INTERACT    = -100000, // stairs, shop, altar, items here
    GP_REST        = -100001, // rest, or wait a turn if enemies are in view
    GP_KEYBOARD    = -100002, // open the Steam on-screen keyboard
    GP_CONFIRM     = -100003, // yes/no: the highlighted answer, else yes
    GP_PANEL_ON    = -100004, // map: move a highlight onto the sidebar
    GP_PANEL_OFF   = -100005, // sidebar: back to the map
    GP_PANEL_CLICK = -100006, // sidebar: click the highlighted square
    GP_PANEL_INFO  = -100007, // sidebar: right-click it (describe)
    GP_PANEL_PREV  = -100008, // sidebar: previous tab
    GP_PANEL_NEXT  = -100009, // sidebar: next tab
    GP_STAIRS_UP   = -100011, // take the up stairs here, else travel up
    GP_STAIRS_DOWN = -100012, // take the down stairs here, else travel down
    GP_SHOUT       = -100013, // shout, without the orders question
    GP_PANEL_DROP  = -100014, // sidebar: drop the highlighted item
    GP_PICK        = -100015, // text screen: list its key choices to pick
};

bool is_special(int key);

// One legend entry: the button, in its colour, then the label.
std::string legend_entry(button btn, const std::string &label);

// A button as shown in text: its symbol in its colour, in markup.
std::string button_markup(button btn);

// The button that sends `key` on this screen, without a trigger held. False
// if none does.
bool button_for_key(context ctx, int key, button &btn);

// Does some button on the map send `key`, in any trigger layer?
bool map_has_key(int key);

// Eight directions, clockwise from up.
enum direction
{
    DIR_NONE = -1,
    DIR_UP, DIR_UP_RIGHT, DIR_RIGHT, DIR_DOWN_RIGHT,
    DIR_DOWN, DIR_DOWN_LEFT, DIR_LEFT, DIR_UP_LEFT,
    DIR_COUNT
};

// The key a button sends. GP_NONE if it does nothing here.
int key_for(context ctx, layer lyr, button btn);

// The key a direction sends. `run` asks for the long version: running on the
// map, jumping on the level map. Menus have only four directions; diagonals
// there return GP_NONE.
int direction_key(context ctx, direction dir, bool run);

// Direction for a stick position. x and y are -1..1 with y down. Returns
// DIR_NONE inside the dead zone.
direction stick_direction(double x, double y, double deadzone);

// Combine two d-pad directions pressed together into a diagonal.
direction combine_dpad(direction first, direction second);

// Does this context hold a stick direction to repeat it (menus, cursors)?
// The map instead turns a long hold into a run.
bool repeats_direction(context ctx);

// Do two d-pad presses close together make a diagonal here?
bool dpad_chords(context ctx);

// Short label for what a button does, "" if nothing. Used by the legend.
std::string label_for(context ctx, layer lyr, button btn);

// Short name of a button, as printed on the Steam Deck.
const char *button_name(button btn);
// The symbol printed on the button where it has one (View, Menu), else its
// name. Used in the on-screen legend.
const char *button_glyph(button btn);

// One-line legend for the current screen, in DCSS formatted-string markup.
// `full` lists every mapped button instead of the common ones.
std::string legend(context ctx, layer lyr, bool full);

}
