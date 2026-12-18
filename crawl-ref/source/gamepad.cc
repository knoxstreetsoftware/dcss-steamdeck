/**
 * @file
 * @brief Gamepad input for local tiles. See gamepad.h.
**/

#include "AppHdr.h"

#ifdef USE_TILE_LOCAL
#ifdef USE_SDL

#include "gamepad.h"

#include <algorithm>
#include <functional>
#include <cstdlib>
#include <cstdio>
#include <cmath>
#include <vector>

#ifdef TARGET_COMPILER_VC
# include <SDL.h>
#else
# include <SDL2/SDL.h>
#endif

#include "cio.h"
#include "env.h"
#include "gamepad-test.h"
#include "libutil.h"
#include "menu.h"
#include "nearby-danger.h"
#include "options.h"
#include "player.h"
#include "scroller.h"
#include "state.h"
#include "terrain.h"
#include "tilesdl.h"
#include "ui.h"

namespace gamepad
{

namespace
{

// Stick thresholds, as a fraction of full tilt.
const double STICK_PRESS   = 0.55; // tilt past this to move
const double STICK_RELEASE = 0.30; // and back under this to let go
const double STICK_AIM     = 0.25; // map: show the move arrows from here
const double TRIGGER_PRESS = 0.50;
const double TURN_MARGIN   = M_PI / 8 + M_PI / 24; // hysteresis between sectors

// Timings, in milliseconds.
const unsigned int STICK_SETTLE  = 30;  // let a flick finish before reading
const unsigned int DPAD_CHORD    = 60;  // two d-pad presses this close = diagonal
const unsigned int WALK_DELAY    = 300; // map: hold to keep walking, first
const unsigned int WALK_RATE     = 140; //   step and after that
const unsigned int REPEAT_DELAY  = 300; // menus and cursors: first repeat
const unsigned int REPEAT_RATE   = 90;  //   and after that
const unsigned int LOOK_DELAY    = 150; // right stick: look, then move cursor
const unsigned int SWITCH_IDLE   = 1000; // ignore a second pad unless idle

enum source { SRC_LSTICK, SRC_RSTICK, SRC_DPAD, SRC_COUNT };

// One thing that can hold a direction.
struct holder
{
    direction dir = DIR_NONE;   // held direction, once sent
    direction pending = DIR_NONE; // waiting for settle or chord
    unsigned int pending_at = 0;
    unsigned int held_at = 0;
    unsigned int next_repeat = 0;
    bool stopped = false;       // map: walking stopped for a monster
};

struct state_t
{
    std::vector<SDL_GameController*> pads;
    SDL_JoystickID active = -1;
    unsigned int active_at = 0;

    holder src[SRC_COUNT];
    double lx = 0, ly = 0, rx = 0, ry = 0;
    bool lt = false, rt = false;
    bool dpad_down[4] = { false, false, false, false }; // up right down left

    bool inited = false;
    int shown_aim = -2; // move arrows as last drawn, to redraw on change

    // Sidebar mode: on, and the centre of the highlighted square.
    bool panel = false;
    coord_def panel_at;
    bool shown_panel = false;

    // The open item description and the keys A, X and Y send there.
    const void *item_screen = nullptr;
    bool shift_click = false;   // shift held for a sidebar drop click
    const void *title_screen = nullptr;
    bool waiting_key = false;   // see key_wait
    std::pair<int, std::string> item_button[3]; // A, X, Y; key 0 = none
} st;

// The action a button does on the open item description, or null.
const std::pair<int, std::string> *item_action(button b)
{
    if (!st.item_screen || ui::top_layout().get() != st.item_screen)
        return nullptr;
    const int slot = b == button::a ? 0 : b == button::x ? 1
                   : b == button::y ? 2 : -1;
    if (slot < 0 || !st.item_button[slot].first)
        return nullptr;
    return &st.item_button[slot];
}

layer current_layer()
{
    if (st.lt && !st.rt)
        return LAYER_LT;
    if (st.rt && !st.lt)
        return LAYER_RT;
    return LAYER_BASE;
}

direction dpad_dir(int i)
{
    static const direction dirs[4] = { DIR_UP, DIR_RIGHT, DIR_DOWN, DIR_LEFT };
    return dirs[i];
}

int dpad_index(Uint8 sdl_button)
{
    switch (sdl_button)
    {
    case SDL_CONTROLLER_BUTTON_DPAD_UP:    return 0;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return 1;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN:  return 2;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT:  return 3;
    default: return -1;
    }
}

bool to_button(Uint8 sdl_button, button &out)
{
    switch (sdl_button)
    {
    case SDL_CONTROLLER_BUTTON_A:             out = button::a; return true;
    case SDL_CONTROLLER_BUTTON_B:             out = button::b; return true;
    case SDL_CONTROLLER_BUTTON_X:             out = button::x; return true;
    case SDL_CONTROLLER_BUTTON_Y:             out = button::y; return true;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:  out = button::lb; return true;
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: out = button::rb; return true;
    case SDL_CONTROLLER_BUTTON_BACK:          out = button::back; return true;
    case SDL_CONTROLLER_BUTTON_START:         out = button::start; return true;
    case SDL_CONTROLLER_BUTTON_LEFTSTICK:     out = button::l3; return true;
    case SDL_CONTROLLER_BUTTON_RIGHTSTICK:    out = button::r3; return true;
    case SDL_CONTROLLER_BUTTON_DPAD_UP:       out = button::up; return true;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN:     out = button::down; return true;
    case SDL_CONTROLLER_BUTTON_DPAD_LEFT:     out = button::left; return true;
    case SDL_CONTROLLER_BUTTON_DPAD_RIGHT:    out = button::right; return true;
    default: return false;
    }
}

void open_pad(int device_index)
{
    if (!SDL_IsGameController(device_index))
        return;
    SDL_GameController *pad = SDL_GameControllerOpen(device_index);
    if (!pad)
        return;
    SDL_JoystickID id = SDL_JoystickInstanceID(
                            SDL_GameControllerGetJoystick(pad));
    for (SDL_GameController *p : st.pads)
    {
        if (SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(p)) == id)
        {
            SDL_GameControllerClose(pad);
            return;
        }
    }
    st.pads.push_back(pad);
    if (getenv("CRAWL_GAMEPAD_DEBUG"))
        fprintf(stderr, "gamepad: opened %s\n", SDL_GameControllerName(pad));
}

void close_pad(SDL_JoystickID id)
{
    for (auto it = st.pads.begin(); it != st.pads.end(); ++it)
    {
        if (SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(*it)) == id)
        {
            SDL_GameControllerClose(*it);
            st.pads.erase(it);
            break;
        }
    }
    if (st.active == id)
        st.active = -1;
}

// Only one pad drives the game at a time, so a pad that shows up twice
// (the Deck's own controls and Steam's virtual pad) can't double inputs.
bool accept_from(SDL_JoystickID id, unsigned int now)
{
    if (st.active == id || st.active == -1
        || now - st.active_at > SWITCH_IDLE)
    {
        st.active = id;
        st.active_at = now;
        return true;
    }
    return false;
}

// Send the game a mouse move to `p`, and a click if `click_button` is set.
// The sidebar only knows the mouse, so the controller acts as one there.
void push_mouse(const coord_def &p, int click_button)
{
    SDL_Event ev = {};
    ev.type = SDL_MOUSEMOTION;
    ev.motion.x = p.x;
    ev.motion.y = p.y;
    SDL_PushEvent(&ev);
    if (!click_button)
        return;
    for (Uint32 type : { SDL_MOUSEBUTTONDOWN, SDL_MOUSEBUTTONUP })
    {
        SDL_Event click = {};
        click.type = type;
        click.button.button = click_button;
        click.button.state = type == SDL_MOUSEBUTTONDOWN ? SDL_PRESSED
                                                         : SDL_RELEASED;
        click.button.clicks = 1;
        click.button.x = p.x;
        click.button.y = p.y;
        SDL_PushEvent(&click);
    }
}

coord_def centre(const pair<coord_def, coord_def> &r)
{
    return (r.first + r.second) / 2;
}

// Put the highlight on the first square of the open tab.
void panel_home()
{
    const auto squares = tiles.panel_tab_squares();
    if (!squares.empty())
        st.panel_at = centre(squares[0]);
    push_mouse(st.panel_at, 0);
}

// Move the highlight to the nearest square that way.
void panel_move(direction dir)
{
    static const int dxs[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
    static const int dys[8] = { -1, -1, 0, 1, 1, 1, 0, -1 };
    const double ux = dxs[dir], uy = dys[dir];
    const double len = std::hypot(ux, uy);

    const coord_def from = st.panel_at;
    double best = 0;
    coord_def to = from;
    for (const auto &r : tiles.panel_targets())
    {
        const coord_def c = centre(r);
        const double vx = c.x - from.x, vy = c.y - from.y;
        const double along = (vx * ux + vy * uy) / len;
        if (along < 4)
            continue;
        const double across = std::fabs(vx * uy - vy * ux) / len;
        // Within 60 degrees of the direction, nearest first, and
        // straight ahead before off to the side.
        if (across > along * 1.8)
            continue;
        const double score = along + 2 * across;
        if (to == from || score < best)
        {
            best = score;
            to = c;
        }
    }
    st.panel_at = to;
    push_mouse(to, 0);
}

// Is a text screen with key choices on top (help, for one)?
bool pick_available()
{
    const formatted_scroller *s = formatted_scroller::top_open();
    return s && !s->key_choices().empty();
}

int resolve(int key)
{
    if (!is_special(key))
        return key;

    switch (key)
    {
    case GP_INTERACT:
    {
        if (!crawl_state.need_save || !in_bounds(you.pos()))
            return 0;
        const dungeon_feature_type feat = env.grid(you.pos());
        // Leaving the dungeon ends the game; never one button away.
        if (feat == DNGN_EXIT_DUNGEON)
            return ';';
        const command_type cmd = feat_stair_direction(feat);
        if (cmd == CMD_GO_UPSTAIRS)
            return '<';
        if (cmd == CMD_GO_DOWNSTAIRS)
            return '>';
        if (you.visible_igrd(you.pos()) != NON_ITEM)
            return ',';
        return ';'; // nothing to use: describe the floor
    }
    case GP_REST:
        if (!crawl_state.need_save)
            return 0;
        // Resting is refused with enemies in view, and with nothing to
        // recover it waits 100 turns. Wait one turn in both cases.
        if (!i_feel_safe() || you.hp == you.hp_max
                              && you.magic_points == you.max_magic_points)
        {
            return 's';
        }
        return '5';
    case GP_SHOUT:
        return crawl_state.need_save ? CK_F6 : 0;
    case GP_STAIRS_UP:
    case GP_STAIRS_DOWN:
    {
        if (!crawl_state.need_save || !in_bounds(you.pos()))
            return 0;
        const bool up = key == GP_STAIRS_UP;
        const command_type here = feat_stair_direction(env.grid(you.pos()));
        if (here == (up ? CMD_GO_UPSTAIRS : CMD_GO_DOWNSTAIRS))
            return up ? '<' : '>';
        // Travel to the level above or below, by the nearest stairs. On
        // D:1 there's no level above, so this never leaves the dungeon.
        return up ? CK_F4 : CK_F5;
    }
    case GP_CONFIRM:
    {
        // Yes/no popups start on the safe answer. A picks whatever is
        // highlighted, so saying yes takes a deliberate move first.
        // A question asked inside a menu (acquirement, shops) has no Yes
        // and No to highlight, and Enter there means the default, often
        // No; only the yes/no popup itself takes Enter.
        const Menu *m = Menu::top_open_menu();
        if (m && m->get_tag() == "prompt" && m->hovered() >= 0)
            return CK_ENTER;
        return 'Y';
    }
    case GP_KEYBOARD:
        open_keyboard();
        return 0;
    case GP_PANEL_ON:
        st.panel = true;
        panel_home();
        return 0;
    case GP_PANEL_OFF:
        st.panel = false;
        // Move the mouse off the sidebar, so its tooltip goes.
        push_mouse(coord_def(1, 1), 0);
        return 0;
    case GP_PANEL_CLICK:
        push_mouse(st.panel_at, SDL_BUTTON_LEFT);
        return 0;
    case GP_PICK:
        return pick_available() ? formatted_scroller::PICK_KEY : 0;
    case GP_PANEL_DROP:
        // The inventory drops on shift+click. Hold shift for this click
        // only; handle_event lets go of it when the click's release
        // comes through. Elsewhere in the sidebar, do nothing.
        if (!tiles.panel_on_inventory(st.panel_at))
            return 0;
        SDL_SetModState(KMOD_LSHIFT);
        st.shift_click = true;
        push_mouse(st.panel_at, SDL_BUTTON_LEFT);
        return 0;
    case GP_PANEL_INFO:
        push_mouse(st.panel_at, SDL_BUTTON_RIGHT);
        return 0;
    case GP_PANEL_PREV:
    case GP_PANEL_NEXT:
        tiles.panel_cycle_tab(key == GP_PANEL_NEXT ? 1 : -1);
        panel_home();
        return 0;
    default:
        return 0;
    }
}

int direction_for(source src, direction dir, bool run)
{
    const context ctx = current_context();
    if (ctx == context::panel)
    {
        if (src != SRC_RSTICK && !run)
            panel_move(dir);
        return 0;
    }
    // The right stick looks around from the map.
    if (src == SRC_RSTICK && ctx == context::map)
        return run ? 0 : 'x';
    return direction_key(ctx, dir, run);
}

// Start holding `dir`: send the first step and set up repeats.
int begin_hold(source src, direction dir, unsigned int now)
{
    holder &h = st.src[src];
    h.dir = dir;
    h.pending = DIR_NONE;
    h.held_at = now;
    h.stopped = false;
    const int key = direction_for(src, dir, false);
    h.next_repeat = now + (key == 'x' ? LOOK_DELAY
                           : current_context() == context::map ? WALK_DELAY
                           : REPEAT_DELAY);
    return key;
}

void release(source src)
{
    st.src[src] = holder();
}

double angle_of(double x, double y)
{
    double a = std::atan2(x, -y);
    return a < 0 ? a + 2 * M_PI : a;
}

double angle_gap(double a, double b)
{
    double d = std::fabs(a - b);
    return std::min(d, 2 * M_PI - d);
}

// Update a stick after it moved. Returns a key to send, or 0.
int update_stick(source src, double x, double y, unsigned int now)
{
    holder &h = st.src[src];
    const double mag = std::hypot(x, y);

    if (h.dir != DIR_NONE)
    {
        if (mag < STICK_RELEASE)
        {
            release(src);
            return 0;
        }
        // Turned well into another direction: that's a new step.
        const double centre = h.dir * M_PI / 4;
        if (mag >= STICK_PRESS && angle_gap(angle_of(x, y), centre) > TURN_MARGIN)
            return begin_hold(src, stick_direction(x, y, 0), now);
        return 0;
    }

    if (mag >= STICK_PRESS)
    {
        if (h.pending == DIR_NONE)
        {
            h.pending = stick_direction(x, y, 0);
            h.pending_at = now;
        }
    }
    else
        h.pending = DIR_NONE;
    return 0;
}

int update_dpad(int index, bool down, unsigned int now)
{
    holder &h = st.src[SRC_DPAD];
    st.dpad_down[index] = down;
    const direction dir = dpad_dir(index);

    if (!down)
    {
        const bool any = std::any_of(std::begin(st.dpad_down),
                                     std::end(st.dpad_down),
                                     [](bool b) { return b; });
        if (h.pending == dir)
        {
            // Released before the chord window closed: a quick tap.
            const direction d = h.pending;
            const int key = begin_hold(SRC_DPAD, d, now);
            release(SRC_DPAD);
            return key;
        }
        if (!any)
            release(SRC_DPAD);
        return 0;
    }

    if (!dpad_chords(current_context()))
        return begin_hold(SRC_DPAD, dir, now);

    if (h.pending != DIR_NONE && now - h.pending_at <= DPAD_CHORD)
        return begin_hold(SRC_DPAD, combine_dpad(h.pending, dir), now);

    if (h.dir != DIR_NONE)
    {
        // Already holding one direction; adding a perpendicular one makes a
        // diagonal step.
        const direction d = combine_dpad(h.dir, dir);
        return begin_hold(SRC_DPAD, d, now);
    }

    h.pending = dir;
    h.pending_at = now;
    return 0;
}

// Pending settles, chords, runs and repeats for one holder.
int due_key(source src, unsigned int now)
{
    holder &h = st.src[src];

    if (h.pending != DIR_NONE)
    {
        const unsigned int wait = src == SRC_DPAD ? DPAD_CHORD : STICK_SETTLE;
        if (now - h.pending_at < wait)
            return 0;
        direction d = h.pending;
        if (src != SRC_DPAD)
        {
            const double x = src == SRC_LSTICK ? st.lx : st.rx;
            const double y = src == SRC_LSTICK ? st.ly : st.ry;
            d = stick_direction(x, y, 0);
        }
        return begin_hold(src, d, now);
    }

    if (h.dir == DIR_NONE)
        return 0;

    const context ctx = current_context();
    if (ctx == context::map)
    {
        // Holding keeps walking a step at a time, like a held key. It
        // stops for good when a monster is in view, so holding the stick
        // never walks you into a fight; tilt again to step or attack.
        if (src == SRC_RSTICK || h.stopped || now < h.next_repeat)
            return 0;
        if (there_are_monsters_nearby(true, true, false))
        {
            h.stopped = true;
            return 0;
        }
        h.next_repeat = now + WALK_RATE;
        return direction_for(src, h.dir, false);
    }
    if (repeats_direction(ctx) && now >= h.next_repeat)
    {
        h.next_repeat = now + REPEAT_RATE;
        return direction_for(src, h.dir, false);
    }
    return 0;
}

unsigned int due_time(source src)
{
    const holder &h = st.src[src];
    if (h.pending != DIR_NONE)
        return h.pending_at + (src == SRC_DPAD ? DPAD_CHORD : STICK_SETTLE);
    if (h.dir == DIR_NONE)
        return 0;
    const context ctx = current_context();
    if (ctx == context::map)
    {
        if (src == SRC_RSTICK || h.stopped)
            return 0;
        return h.next_repeat;
    }
    if (repeats_direction(ctx))
        return h.next_repeat;
    return 0;
}

double axis_value(Sint16 v)
{
    return std::max(-1.0, v / 32767.0);
}

}

void init()
{
    if (st.inited)
        return;
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "0");
    if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) != 0)
        return;
    st.inited = true;
    for (int i = 0; i < SDL_NumJoysticks(); ++i)
        open_pad(i);
    gamepad_test::init();
}

void shutdown()
{
    for (SDL_GameController *p : st.pads)
        SDL_GameControllerClose(p);
    st.pads.clear();
}

bool connected()
{
    return !st.pads.empty();
}

context current_context()
{
    const mouse_mode mode = mouse_control::current_mode();
    if (mode == MOUSE_MODE_YESNO)
        return context::yesno;
    if (mode == MOUSE_MODE_MORE)
        return context::more;
    // Most text prompts (search, travel, inscribe, notes) read a line
    // without setting a prompt mouse mode.
    if (line_input_active())
        return context::prompt;

    if (ui::has_layout())
    {
        if (ui::current_keymap() == KMC_LEVELMAP)
            return context::levelmap;
        if (ui::current_keymap() == KMC_TARGETING)
            return context::target;
        if (const Menu *m = Menu::top_open_menu())
        {
            return m->is_set(MF_MULTISELECT) ? context::multimenu
                                             : context::menu;
        }
        if (mode == MOUSE_MODE_PROMPT)
            return context::prompt;
        if (st.title_screen && ui::top_layout().get() == st.title_screen)
            return context::title;
        return context::popup;
    }

    // Waiting for a key outside the command read (it sets
    // MOUSE_MODE_COMMAND): a message-line question. This comes before the
    // sidebar, which can ask one (Adjust, on its command tab).
    if (mode == MOUSE_MODE_NORMAL && st.waiting_key)
        return context::prompt;

    switch (mode)
    {
    case MOUSE_MODE_TARGET:
    case MOUSE_MODE_TARGET_DIR:
    case MOUSE_MODE_TARGET_PATH:
        return context::target;
    case MOUSE_MODE_PROMPT:
        return context::prompt;
    default:
        return st.panel ? context::panel : context::map;
    }
}

static bool _handle_event(const SDL_Event &ev, int &key, bool &redraw)
{
    key = 0;
    redraw = false;
    const unsigned int now = SDL_GetTicks();

    switch (ev.type)
    {
    case SDL_CONTROLLERDEVICEADDED:
        open_pad(ev.cdevice.which);
        redraw = true;
        return true;

    case SDL_CONTROLLERDEVICEREMOVED:
        close_pad(ev.cdevice.which);
        redraw = true;
        return true;

    case SDL_CONTROLLERBUTTONDOWN:
    case SDL_CONTROLLERBUTTONUP:
    {
        const bool down = ev.type == SDL_CONTROLLERBUTTONDOWN;
        if (!accept_from(ev.cbutton.which, now))
            return true;

        const int di = dpad_index(ev.cbutton.button);
        const context ctx = current_context();
        const layer lyr = current_layer();
        if (di >= 0)
        {
            // In a trigger layer the d-pad runs commands instead of moving.
            button b;
            if (lyr != LAYER_BASE && to_button(ev.cbutton.button, b)
                && key_for(ctx, lyr, b) != GP_NONE)
            {
                if (down)
                    key = resolve(key_for(ctx, lyr, b));
                return true;
            }
            key = update_dpad(di, down, now);
            return true;
        }

        button b;
        if (!down || !to_button(ev.cbutton.button, b))
            return true;
        if (const auto *act = item_action(b))
        {
            key = act->first;
            return true;
        }
        key = resolve(key_for(ctx, lyr, b));
        return true;
    }

    case SDL_CONTROLLERAXISMOTION:
    {
        if (!accept_from(ev.caxis.which, now))
            return true;
        const double v = axis_value(ev.caxis.value);
        switch (ev.caxis.axis)
        {
        case SDL_CONTROLLER_AXIS_LEFTX:
            st.lx = v;
            key = update_stick(SRC_LSTICK, st.lx, st.ly, now);
            break;
        case SDL_CONTROLLER_AXIS_LEFTY:
            st.ly = v;
            key = update_stick(SRC_LSTICK, st.lx, st.ly, now);
            break;
        case SDL_CONTROLLER_AXIS_RIGHTX:
            st.rx = v;
            key = update_stick(SRC_RSTICK, st.rx, st.ry, now);
            break;
        case SDL_CONTROLLER_AXIS_RIGHTY:
            st.ry = v;
            key = update_stick(SRC_RSTICK, st.rx, st.ry, now);
            break;
        case SDL_CONTROLLER_AXIS_TRIGGERLEFT:
        case SDL_CONTROLLER_AXIS_TRIGGERRIGHT:
        {
            bool &held = ev.caxis.axis == SDL_CONTROLLER_AXIS_TRIGGERLEFT
                         ? st.lt : st.rt;
            // Hysteresis so a trigger resting near the line doesn't flicker.
            const bool now_held = held ? v > TRIGGER_PRESS / 2
                                       : v > TRIGGER_PRESS;
            if (now_held != held)
            {
                held = now_held;
                redraw = true;
            }
            break;
        }
        default:
            break;
        }
        return true;
    }

    case SDL_CONTROLLERDEVICEREMAPPED:
    case SDL_CONTROLLERTOUCHPADDOWN:
    case SDL_CONTROLLERTOUCHPADMOTION:
    case SDL_CONTROLLERTOUCHPADUP:
    case SDL_CONTROLLERSENSORUPDATE:
    case SDL_JOYAXISMOTION:
    case SDL_JOYBALLMOTION:
    case SDL_JOYHATMOTION:
    case SDL_JOYBUTTONDOWN:
    case SDL_JOYBUTTONUP:
    case SDL_JOYDEVICEADDED:
    case SDL_JOYDEVICEREMOVED:
        return true;

    default:
        return false;
    }
}

bool handle_event(const SDL_Event &ev, int &key, bool &redraw)
{
    // A sidebar drop's click has been read (shift and all): let go of shift.
    if (ev.type == SDL_MOUSEBUTTONUP && st.shift_click)
    {
        st.shift_click = false;
        SDL_SetModState(KMOD_NONE);
    }
    if (!_handle_event(ev, key, redraw))
        return false;
    // Redraw when the move arrows change, also when no key is sent.
    direction dir;
    bool moving;
    const int aim = move_aim(dir, moving) ? dir * 2 + moving : -1;
    if (aim != st.shown_aim)
    {
        st.shown_aim = aim;
        redraw = true;
    }
    // The legend and highlight change when sidebar mode starts or ends.
    if (st.panel != st.shown_panel)
    {
        st.shown_panel = st.panel;
        redraw = true;
    }
    return true;
}

bool panel_cursor(coord_def &at)
{
    if (current_context() != context::panel)
        return false;
    at = st.panel_at;
    return true;
}

bool move_aim(direction &dir, bool &moving)
{
    if (!connected() || current_context() != context::map)
        return false;
    for (source s : { SRC_DPAD, SRC_LSTICK })
    {
        if (st.src[s].dir != DIR_NONE)
        {
            dir = st.src[s].dir;
            moving = true;
            return true;
        }
    }
    if (std::hypot(st.lx, st.ly) >= STICK_AIM)
    {
        dir = stick_direction(st.lx, st.ly, 0);
        moving = false;
        return true;
    }
    return false;
}

int ms_until_due(unsigned int now)
{
    int best = -1;
    for (int s = 0; s < SRC_COUNT; ++s)
    {
        const unsigned int t = due_time(static_cast<source>(s));
        if (!t)
            continue;
        const int wait = t > now ? static_cast<int>(t - now) : 0;
        if (best < 0 || wait < best)
            best = wait;
    }
    return best;
}

int poll_due(unsigned int now)
{
    for (int s = 0; s < SRC_COUNT; ++s)
        if (int key = due_key(static_cast<source>(s), now))
            return key;
    return 0;
}

std::string current_legend()
{
    if (!connected() || !Options.gamepad_hints)
        return "";
    if (item_action(button::a) || item_action(button::x)
        || item_action(button::y))
    {
        std::string out;
        for (button b : { button::a, button::x, button::y })
            if (const auto *act = item_action(b))
                out += legend_entry(b, act->second) + "  ";
        for (button b : { button::b, button::lb, button::rb })
        {
            const std::string label = label_for(context::popup, LAYER_BASE, b);
            if (!label.empty())
                out += legend_entry(b, label) + "  ";
        }
        return out.substr(0, out.size() - 2);
    }
    std::string out = legend(current_context(), current_layer(), false);
    // X lists a text screen's choices, when it has any.
    const std::string pick = legend_entry(button::x, "Choose");
    const auto at = out.find(pick);
    if (at != std::string::npos && !pick_available())
        out.erase(at, pick.size() + (at + pick.size() < out.size() ? 2 : 0));
    return out;
}

void set_item_actions(const void *screen,
                      const std::vector<std::pair<int, std::string>> &actions)
{
    st.item_screen = screen;
    for (auto &slot : st.item_button)
        slot = { 0, "" };
    if (!screen)
        return;
    // A: the main action (wear, take off, drink...). X: drop, or pick up
    // from the floor. Y: the next one left, such as inscribe.
    std::vector<bool> used(actions.size(), false);
    auto take = [&](int slot, std::function<bool(int)> pick)
    {
        for (size_t i = 0; i < actions.size(); ++i)
        {
            if (!used[i] && pick(actions[i].first))
            {
                used[i] = true;
                st.item_button[slot] = actions[i];
                return;
            }
        }
    };
    take(0, [](int k) { return k != 'd' && k != 'g' && k != 'i'
                               && k != '='; });
    take(1, [](int k) { return k == 'd' || k == 'g'; });
    take(2, [](int) { return true; });
}

std::string item_buttons_text()
{
    static const button slots[3] = { button::a, button::x, button::y };
    std::string text;
    for (int i = 0; i < 3; ++i)
    {
        if (!st.item_button[i].first)
            continue;
        if (!text.empty())
            text += "   ";
        text += legend_entry(slots[i], st.item_button[i].second);
    }
    return text;
}

bool item_key_on_button(int key)
{
    for (const auto &slot : st.item_button)
        if (slot.first && slot.first == key)
            return true;
    return false;
}

std::string yesno_text(const std::string &text, bool markup)
{
    if (!connected())
        return text;
    const std::string buttons = markup
        ? "(" + button_markup(button::a) + " yes, "
              + button_markup(button::b) + " no)"
        : "(A yes, B no)";
    std::string out = text;
    for (const char *yn : { "(y/n)", "(Y/n)", "(y/N)", "(Y/N)" })
    {
        const std::string::size_type at = out.find(yn);
        if (at != std::string::npos)
            out.replace(at, strlen(yn), buttons);
    }
    return out;
}

void set_title_screen(const void *popup)
{
    st.title_screen = popup;
}

key_wait::key_wait() : m_prev(st.waiting_key)
{
    st.waiting_key = true;
}

key_wait::~key_wait()
{
    st.waiting_key = m_prev;
}

void open_keyboard()
{
    // Steam opens its on-screen keyboard for this link, in Game Mode and on
    // the desktop. Without Steam it does nothing.
    SDL_OpenURL("steam://open/keyboard");
}

}

#endif
#endif
