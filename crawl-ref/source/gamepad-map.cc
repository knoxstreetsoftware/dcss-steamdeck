/**
 * @file
 * @brief Gamepad button layout. See gamepad-map.h.
**/

#include "AppHdr.h"

#include "gamepad-map.h"

#include <cmath>

#include "cio.h"
#include "defines.h"

namespace gamepad
{

namespace
{

struct binding
{
    context ctx;
    layer lyr;
    button btn;
    int key;
    const char *label;
};

using B = button;
using C = context;

// The whole layout. A button missing from a context does nothing there.
// Directions (d-pad, sticks) are handled by direction_key(), not here.
const binding bindings[] =
{
    // Normal play.
    { C::map, LAYER_BASE, B::a,     GP_INTERACT,  "Use" },
    { C::map, LAYER_BASE, B::b,     GP_REST,      "Rest" },
    { C::map, LAYER_BASE, B::x,     'o',          "Explore" },
    { C::map, LAYER_BASE, B::y,     CONTROL('I'), "Fight" },
    { C::map, LAYER_BASE, B::lb,    'z',          "Cast" },
    { C::map, LAYER_BASE, B::rb,    'f',          "Fire" },
    { C::map, LAYER_BASE, B::back,  GP_PANEL_ON,  "Sidebar" },
    { C::map, LAYER_BASE, B::start, CK_F2,        "Menu" },
    { C::map, LAYER_BASE, B::l3,    'X',          "Map" },
    { C::map, LAYER_BASE, B::r3,    'x',          "Look" },

    // LT held: using things.
    { C::map, LAYER_LT, B::a,     'q',  "Drink" },
    { C::map, LAYER_LT, B::b,     'r',  "Read" },
    { C::map, LAYER_LT, B::x,     'V',  "Evoke" },
    { C::map, LAYER_LT, B::y,     'a',  "Ability" },
    { C::map, LAYER_LT, B::lb,    'e',  "Equip" },
    { C::map, LAYER_LT, B::rb,    'c',  "Unequip" },
    { C::map, LAYER_LT, B::up,    GP_STAIRS_UP,   "Stairs up" },
    { C::map, LAYER_LT, B::down,  GP_STAIRS_DOWN, "Stairs down" },
    { C::map, LAYER_LT, B::left,  'd',  "Drop" },
    { C::map, LAYER_LT, B::right, ',',  "Pick up" },
    { C::map, LAYER_LT, B::back,  'G',  "Travel" },
    { C::map, LAYER_LT, B::start, CK_F1, "Game menu" },

    // RT held: information and small actions.
    { C::map, LAYER_RT, B::a,     'm',          "Skills" },
    { C::map, LAYER_RT, B::b,     GP_SHOUT,     "Shout" },
    { C::map, LAYER_RT, B::x,     CONTROL('O'), "Overview" },
    { C::map, LAYER_RT, B::y,     CONTROL('P'), "Messages" },
    { C::map, LAYER_RT, B::lb,    'M',          "Spell library" },
    { C::map, LAYER_RT, B::rb,    ')',          "Next ammo" },
    { C::map, LAYER_RT, B::up,    '%',          "Character" },
    { C::map, LAYER_RT, B::down,  '^',          "Religion" },
    { C::map, LAYER_RT, B::left,  'I',          "Spells" },
    { C::map, LAYER_RT, B::right, 'A',          "Mutations" },
    { C::map, LAYER_RT, B::back,  CK_F3,        "Find all" },
    { C::map, LAYER_RT, B::start, '?',          "Help" },

    // Aiming and looking.
    { C::target, LAYER_BASE, B::a,     CK_ENTER, "Select" },
    { C::target, LAYER_BASE, B::b,     ESCAPE,   "Cancel" },
    { C::target, LAYER_BASE, B::x,     'v',      "Describe" },
    { C::target, LAYER_BASE, B::y,     '.',      "Stop here" },
    { C::target, LAYER_BASE, B::lb,    '-',      "Prev target" },
    { C::target, LAYER_BASE, B::rb,    '+',      "Next target" },
    { C::target, LAYER_BASE, B::r3,    ESCAPE,   "Cancel" },

    // The X map.
    // The sidebar: inventory, spells, commands and the rest, by highlight.
    { C::panel, LAYER_BASE, B::a,     GP_PANEL_CLICK, "Use" },
    { C::panel, LAYER_BASE, B::b,     GP_PANEL_OFF,   "Back" },
    { C::panel, LAYER_BASE, B::x,     GP_PANEL_DROP,  "Drop" },
    { C::panel, LAYER_BASE, B::y,     GP_PANEL_INFO,  "Describe" },
    { C::panel, LAYER_BASE, B::lb,    GP_PANEL_PREV,  "Prev tab" },
    { C::panel, LAYER_BASE, B::rb,    GP_PANEL_NEXT,  "Next tab" },
    { C::panel, LAYER_BASE, B::back,  GP_PANEL_OFF,   "Back" },
    { C::panel, LAYER_BASE, B::start, 'i',            "Item list" },

    { C::levelmap, LAYER_BASE, B::a,     '.',    "Travel" },
    { C::levelmap, LAYER_BASE, B::b,     ESCAPE, "Close" },
    { C::levelmap, LAYER_BASE, B::x,     '<',    "Up stairs" },
    { C::levelmap, LAYER_BASE, B::y,     '>',    "Down stairs" },
    { C::levelmap, LAYER_BASE, B::lb,    '[',    "Prev level" },
    { C::levelmap, LAYER_BASE, B::rb,    ']',    "Next level" },
    { C::levelmap, LAYER_BASE, B::back,  '@',    "Find you" },
    { C::levelmap, LAYER_BASE, B::start, 'v',    "Describe" },
    { C::levelmap, LAYER_BASE, B::l3,    ESCAPE, "Close" },

    // Single-choice menus.
    { C::menu, LAYER_BASE, B::a,  CK_ENTER, "Select" },
    { C::menu, LAYER_BASE, B::b,  ESCAPE,   "Back" },
    { C::menu, LAYER_BASE, B::y,  '\'',     "Describe" },
    { C::menu, LAYER_BASE, B::lb, CK_PGUP,  "Page up" },
    { C::menu, LAYER_BASE, B::rb, CK_PGDN,  "Page down" },

    // Menus where several things can be chosen (pick up, drop).
    { C::multimenu, LAYER_BASE, B::a,    '.',      "Mark" },
    { C::multimenu, LAYER_BASE, B::x,    CK_ENTER, "Done" },
    { C::multimenu, LAYER_BASE, B::b,    ESCAPE,   "Back" },
    { C::multimenu, LAYER_BASE, B::y,    '\'',     "Describe" },
    { C::multimenu, LAYER_BASE, B::back, ',',      "Mark all" },
    { C::multimenu, LAYER_BASE, B::lb,   CK_PGUP,  "Page up" },
    { C::multimenu, LAYER_BASE, B::rb,   CK_PGDN,  "Page down" },

    // Other windows.
    { C::popup, LAYER_BASE, B::a,  CK_ENTER, "OK" },
    { C::popup, LAYER_BASE, B::b,  ESCAPE,   "Back" },
    { C::popup, LAYER_BASE, B::x,  GP_PICK,  "Choose" },
    { C::popup, LAYER_BASE, B::lb, CK_PGUP,  "Page up" },
    { C::popup, LAYER_BASE, B::rb, CK_PGDN,  "Page down" },

    // The title screen. Typing a name needs the keyboard; Y rolls one.
    { C::title, LAYER_BASE, B::a,  CK_ENTER,    "OK" },
    { C::title, LAYER_BASE, B::b,  ESCAPE,      "Back" },
    { C::title, LAYER_BASE, B::x,  GP_KEYBOARD, "Type name" },
    { C::title, LAYER_BASE, B::y,  '*',         "New name" },

    // Typing.
    { C::prompt, LAYER_BASE, B::a, CK_ENTER,    "OK" },
    { C::prompt, LAYER_BASE, B::b, ESCAPE,      "Cancel" },
    { C::prompt, LAYER_BASE, B::x, GP_KEYBOARD, "Keyboard" },
    { C::prompt, LAYER_BASE, B::y, '?',         "List" },

    { C::yesno, LAYER_BASE, B::a, GP_CONFIRM, "Choose" },
    { C::yesno, LAYER_BASE, B::b, 'N', "No" },

    { C::more, LAYER_BASE, B::a, CK_ENTER, "Next" },
    { C::more, LAYER_BASE, B::b, ESCAPE,   "Skip" },
};

const binding *find(context ctx, layer lyr, button btn)
{
    for (const binding &b : bindings)
        if (b.ctx == ctx && b.lyr == lyr && b.btn == btn)
            return &b;
    return nullptr;
}

// Keys for each direction, clockwise from up.
const int arrow_keys[DIR_COUNT] =
{
    CK_UP, CK_PGUP, CK_RIGHT, CK_PGDN, CK_DOWN, CK_END, CK_LEFT, CK_HOME
};
const int shift_arrow_keys[DIR_COUNT] =
{
    CK_SHIFT_UP, CK_SHIFT_PGUP, CK_SHIFT_RIGHT, CK_SHIFT_PGDN,
    CK_SHIFT_DOWN, CK_SHIFT_END, CK_SHIFT_LEFT, CK_SHIFT_HOME
};

bool is_diagonal(direction d)
{
    return d == DIR_UP_RIGHT || d == DIR_DOWN_RIGHT
           || d == DIR_DOWN_LEFT || d == DIR_UP_LEFT;
}

}

bool map_has_key(int key)
{
    for (const binding &b : bindings)
        if (b.ctx == C::map && b.key == key)
            return true;
    return false;
}

bool is_special(int key)
{
    return key <= GP_INTERACT && key >= GP_PICK;
}

int key_for(context ctx, layer lyr, button btn)
{
    // Trigger layers exist only on the map; elsewhere a held trigger is
    // ignored so a half-pressed trigger never makes a button go dead.
    if (ctx != context::map)
        lyr = LAYER_BASE;

    if (const binding *b = find(ctx, lyr, btn))
        return b->key;

    // Every screen can be left with B, and every --more-- with any button.
    if (ctx == context::more)
        return CK_ENTER;
    return GP_NONE;
}

int direction_key(context ctx, direction dir, bool run)
{
    if (dir == DIR_NONE)
        return GP_NONE;

    switch (ctx)
    {
    case context::map:
    case context::levelmap:
        return run ? shift_arrow_keys[dir] : arrow_keys[dir];
    case context::target:
        return arrow_keys[dir];
    case context::more:
        return GP_NONE;
    case context::yesno:
    case context::prompt:
        // Line editing and the yes/no popup only use four directions.
        return is_diagonal(dir) ? GP_NONE : arrow_keys[dir];
    default:
        // Menus: PgUp/PgDn/Home/End would page or jump, so no diagonals.
        return is_diagonal(dir) ? GP_NONE : arrow_keys[dir];
    }
}

direction stick_direction(double x, double y, double deadzone)
{
    if (std::hypot(x, y) < deadzone)
        return DIR_NONE;
    // Angle clockwise from up, in eighths of a turn.
    double angle = std::atan2(x, -y); // -pi..pi, 0 = up, pi/2 = right
    if (angle < 0)
        angle += 2 * M_PI;
    int sector = static_cast<int>(std::floor(angle / (M_PI / 4) + 0.5)) % 8;
    return static_cast<direction>(sector);
}

direction combine_dpad(direction first, direction second)
{
    auto has = [&](direction d) { return first == d || second == d; };
    if (has(DIR_UP) && has(DIR_RIGHT))
        return DIR_UP_RIGHT;
    if (has(DIR_DOWN) && has(DIR_RIGHT))
        return DIR_DOWN_RIGHT;
    if (has(DIR_DOWN) && has(DIR_LEFT))
        return DIR_DOWN_LEFT;
    if (has(DIR_UP) && has(DIR_LEFT))
        return DIR_UP_LEFT;
    // Opposite directions, or the same one twice: keep the later press.
    return second;
}

bool repeats_direction(context ctx)
{
    return ctx != context::map && ctx != context::more
           && ctx != context::yesno;
}

bool dpad_chords(context ctx)
{
    return ctx == context::map || ctx == context::target
           || ctx == context::levelmap;
}

std::string label_for(context ctx, layer lyr, button btn)
{
    if (ctx != context::map)
        lyr = LAYER_BASE;
    if (const binding *b = find(ctx, lyr, btn))
        return b->label;
    return "";
}

const char *button_name(button btn)
{
    switch (btn)
    {
    case B::a:     return "A";
    case B::b:     return "B";
    case B::x:     return "X";
    case B::y:     return "Y";
    case B::lb:    return "L1";
    case B::rb:    return "R1";
    case B::lt:    return "L2";
    case B::rt:    return "R2";
    case B::back:  return "View";
    case B::start: return "Menu";
    case B::l3:    return "L3";
    case B::r3:    return "R3";
    case B::up:    return "Up";
    case B::down:  return "Down";
    case B::left:  return "Left";
    case B::right: return "Right";
    default:       return "?";
    }
}

const char *button_glyph(button btn)
{
    // The Deck's View and Menu buttons are marked with symbols, not words.
    switch (btn)
    {
    case B::back:  return "\u2750"; // ❐, closest to View's two squares
    case B::start: return "\u2261"; // ≡, as on the Menu button
    default:       return button_name(btn);
    }
}

static const char *_button_colour(button btn)
{
    switch (btn)
    {
    case B::a: return "lightgreen";
    case B::b: return "lightred";
    case B::x: return "lightblue";
    case B::y: return "yellow";
    default:   return "white";
    }
}

std::string legend(context ctx, layer lyr, bool full)
{
    if (ctx != context::map)
        lyr = LAYER_BASE;

    // The order buttons are listed in.
    static const button order[] =
    {
        B::a, B::b, B::x, B::y, B::lb, B::rb,
        B::up, B::down, B::left, B::right,
        B::l3, B::r3, B::back, B::start,
    };

    std::string out;
    auto add = [&](const std::string &name, const char *colour,
                   const std::string &label)
    {
        if (!out.empty())
            out += "  ";
        out += std::string("<") + colour + ">" + name + "</" + colour + "> "
               + label;
    };

    if (ctx == context::map && lyr == LAYER_LT)
        out = "<yellow>L2</yellow>:";
    else if (ctx == context::map && lyr == LAYER_RT)
        out = "<yellow>R2</yellow>:";

    for (button btn : order)
    {
        // The short legend skips the rarer buttons on the map.
        if (!full && ctx == context::map && lyr == LAYER_BASE
            && (btn == B::l3 || btn == B::r3))
        {
            continue;
        }
        const std::string label = label_for(ctx, lyr, btn);
        if (!label.empty())
            add(button_glyph(btn), _button_colour(btn), label);
    }

    if (ctx == context::map && lyr == LAYER_BASE)
    {
        add("L2", "white", "Items");
        add("R2", "white", "Info");
    }
    return out;
}

std::string button_markup(button btn)
{
    const char *colour = _button_colour(btn);
    return std::string("<") + colour + ">" + button_glyph(btn) + "</"
           + colour + ">";
}

bool button_for_key(context ctx, int key, button &btn)
{
    for (const binding &b : bindings)
    {
        if (b.ctx == ctx && b.lyr == LAYER_BASE && b.key == key)
        {
            btn = b.btn;
            return true;
        }
    }
    return false;
}

std::string legend_entry(button btn, const std::string &label)
{
    const char *colour = _button_colour(btn);
    return std::string("<") + colour + ">" + button_glyph(btn) + "</"
           + colour + "> " + label;
}

}
