/**
 * @file
 * @brief Gamepad input for local tiles: reads SDL game controllers and turns
 *        them into key presses, using the layout in gamepad-map.h.
**/

#pragma once

#ifdef USE_TILE_LOCAL

#include <string>
#include <utility>
#include <vector>

#include "gamepad-map.h"

union SDL_Event;

namespace gamepad
{

// Call once SDL video is up.
void init();
void shutdown();

// Is a controller plugged in?
bool connected();

// Feed one SDL event. Returns true if it was a controller event; then `key`
// is the key to send (0 for none) and `redraw` says the legend changed.
bool handle_event(const SDL_Event &ev, int &key, bool &redraw);

// Milliseconds until a held direction or d-pad chord needs attention, or -1.
int ms_until_due(unsigned int now);

// A key that is due now (held direction repeat, run, d-pad chord), or 0.
int poll_due(unsigned int now);

// What the screen is doing right now.
context current_context();

// Held while the game waits for a key. A wait outside the main command read,
// with no window open, is a question on the message line (a letter, Enter or
// Escape), so the buttons work as in a text prompt there.
class key_wait
{
public:
    key_wait();
    ~key_wait();
private:
    bool m_prev;
};

// The direction the left stick or d-pad points on the map, for the arrows
// around the player. `moving` is false while the stick is only tilted a
// little: aiming, not yet stepping. False when there's nothing to show.
bool move_aim(direction &dir, bool &moving);

// Sidebar mode (View on the map). The point the highlight is on, if it's up.
bool panel_cursor(coord_def &at);

// While an item's description is the top screen, A, X and Y do its actions
// (wear, take off, drop...). `actions` are the keys with their labels, in
// the order the screen lists them. Pass nullptr to clear.
void set_item_actions(const void *screen,
                      const std::vector<std::pair<int, std::string>> &actions);

// The item screen's actions on A, X and Y, as "A Take off  X Drop", in
// markup. "" when none are set.
std::string item_buttons_text();

// Is this item action key on one of those buttons?
bool item_key_on_button(int key);

// With a controller connected, swaps "(y/n)", "(Y/n)", "(y/N)" and "(Y/N)"
// for "(A yes, B no)". `markup` colours the buttons. Unchanged otherwise.
std::string yesno_text(const std::string &text, bool markup);

// The title screen's popup while it shows, else nullptr. Its buttons
// differ: X types a name, Y rolls a random one.
void set_title_screen(const void *popup);

// The legend to draw, in formatted-string markup, or "" for none.
std::string current_legend();

// Ask Steam to show its on-screen keyboard.
void open_keyboard();

}

#endif
