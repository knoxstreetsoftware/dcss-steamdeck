/**
 * @file
 * @brief Scripted virtual gamepad for testing, off unless
 *        CRAWL_GAMEPAD_SCRIPT names a script file.
 *
 * Script lines, run in order:
 *   wait MS          pause
 *   tap BUTTON       press and release (a b x y lb rb back start l3 r3
 *                    up down left right)
 *   down BUTTON / up BUTTON
 *   axis AXIS VALUE  lx ly rx ry lt rt, value -1..1
 *   text STRING      type text as if from a keyboard
 *   key NAME         enter, escape, or a single character
 *   shot FILE        save the next frame as a PNG
 *   quit             exit at once
 * Blank lines and lines starting with # are skipped.
**/

#include "AppHdr.h"

#ifdef USE_TILE_LOCAL
#ifdef USE_SDL

#include "gamepad-test.h"

#include <cstdlib>
#include <fstream>
#include <sstream>
#include <vector>

#ifdef TARGET_COMPILER_VC
# include <SDL.h>
#else
# include <SDL2/SDL.h>
#endif
#include <SDL_image.h>

#ifdef TARGET_COMPILER_VC
# include <SDL_opengl.h>
#else
# include <SDL2/SDL_opengl.h>
#endif
#include "stringutil.h"

namespace gamepad_test
{

namespace
{

struct step
{
    std::string op;
    std::string arg;
    std::string arg2;
};

std::vector<step> steps;
size_t next_step = 0;
unsigned int next_at = 0;
SDL_Joystick *joy = nullptr;
std::string pending_shot;

int button_index(const std::string &name)
{
    static const std::pair<const char *, int> names[] =
    {
        { "a", SDL_CONTROLLER_BUTTON_A },
        { "b", SDL_CONTROLLER_BUTTON_B },
        { "x", SDL_CONTROLLER_BUTTON_X },
        { "y", SDL_CONTROLLER_BUTTON_Y },
        { "back", SDL_CONTROLLER_BUTTON_BACK },
        { "start", SDL_CONTROLLER_BUTTON_START },
        { "l3", SDL_CONTROLLER_BUTTON_LEFTSTICK },
        { "r3", SDL_CONTROLLER_BUTTON_RIGHTSTICK },
        { "lb", SDL_CONTROLLER_BUTTON_LEFTSHOULDER },
        { "rb", SDL_CONTROLLER_BUTTON_RIGHTSHOULDER },
        { "up", SDL_CONTROLLER_BUTTON_DPAD_UP },
        { "down", SDL_CONTROLLER_BUTTON_DPAD_DOWN },
        { "left", SDL_CONTROLLER_BUTTON_DPAD_LEFT },
        { "right", SDL_CONTROLLER_BUTTON_DPAD_RIGHT },
    };
    for (const auto &n : names)
        if (name == n.first)
            return n.second;
    return -1;
}

int axis_index(const std::string &name)
{
    if (name == "lx") return SDL_CONTROLLER_AXIS_LEFTX;
    if (name == "ly") return SDL_CONTROLLER_AXIS_LEFTY;
    if (name == "rx") return SDL_CONTROLLER_AXIS_RIGHTX;
    if (name == "ry") return SDL_CONTROLLER_AXIS_RIGHTY;
    if (name == "lt") return SDL_CONTROLLER_AXIS_TRIGGERLEFT;
    if (name == "rt") return SDL_CONTROLLER_AXIS_TRIGGERRIGHT;
    return -1;
}

void push_text(const std::string &text)
{
    SDL_Event ev;
    SDL_zero(ev);
    ev.type = SDL_TEXTINPUT;
    SDL_strlcpy(ev.text.text, text.c_str(), sizeof(ev.text.text));
    SDL_PushEvent(&ev);
}

void push_key(SDL_Keycode sym)
{
    SDL_Event ev;
    SDL_zero(ev);
    ev.type = SDL_KEYDOWN;
    ev.key.state = SDL_PRESSED;
    ev.key.keysym.sym = sym;
    ev.key.keysym.scancode = SDL_GetScancodeFromKey(sym);
    SDL_PushEvent(&ev);
    ev.type = SDL_KEYUP;
    ev.key.state = SDL_RELEASED;
    SDL_PushEvent(&ev);
}

// Run one step. Returns how long to wait before the next.
unsigned int run(const step &s, bool &redraw)
{
    if (s.op == "wait")
        return atoi(s.arg.c_str());
    if (s.op == "down" || s.op == "up")
    {
        const int b = button_index(s.arg);
        if (b >= 0)
            SDL_JoystickSetVirtualButton(joy, b, s.op == "down");
        return 0;
    }
    if (s.op == "axis")
    {
        const int a = axis_index(s.arg);
        double v = atof(s.arg2.c_str());
        if (a == SDL_CONTROLLER_AXIS_TRIGGERLEFT
            || a == SDL_CONTROLLER_AXIS_TRIGGERRIGHT)
        {
            // Triggers run 0..1 but the virtual axis is -1..1.
            v = v * 2 - 1;
        }
        if (a >= 0)
            SDL_JoystickSetVirtualAxis(joy, a, static_cast<Sint16>(v * 32767));
        return 0;
    }
    if (s.op == "text")
    {
        push_text(s.arg + (s.arg2.empty() ? "" : " " + s.arg2));
        return 0;
    }
    if (s.op == "key")
    {
        if (s.arg == "enter")
            push_key(SDLK_RETURN);
        else if (s.arg == "escape")
            push_key(SDLK_ESCAPE);
        else
            push_text(s.arg);
        return 0;
    }
    if (s.op == "shot")
    {
        pending_shot = s.arg;
        redraw = true;
        return 0;
    }
    if (s.op == "quit")
        _exit(0);
    return 0;
}

}

void init()
{
    const char *path = getenv("CRAWL_GAMEPAD_SCRIPT");
    if (!path || !*path)
        return;

    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line))
    {
        std::istringstream ls(line);
        step s;
        ls >> s.op;
        if (s.op.empty() || s.op[0] == '#')
            continue;
        ls >> s.arg;
        std::getline(ls, s.arg2);
        s.arg2 = trimmed_string(s.arg2);
        if (s.op == "tap")
        {
            steps.push_back({"down", s.arg, ""});
            steps.push_back({"wait", "60", ""});
            steps.push_back({"up", s.arg, ""});
            steps.push_back({"wait", "200", ""});
        }
        else
            steps.push_back(s);
    }

    const int index = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,
                                                SDL_CONTROLLER_AXIS_MAX,
                                                SDL_CONTROLLER_BUTTON_MAX, 0);
    if (index < 0)
    {
        fprintf(stderr, "gamepad test: %s\n", SDL_GetError());
        steps.clear();
        return;
    }
    joy = SDL_JoystickOpen(index);
    // Triggers rest at -1 on the virtual pad, which reads as 0 pressure.
    SDL_JoystickSetVirtualAxis(joy, SDL_CONTROLLER_AXIS_TRIGGERLEFT, -32768);
    SDL_JoystickSetVirtualAxis(joy, SDL_CONTROLLER_AXIS_TRIGGERRIGHT, -32768);
    next_at = SDL_GetTicks() + 500;
}

bool active()
{
    return next_step < steps.size();
}

int ms_until_due(unsigned int now)
{
    if (!active())
        return -1;
    return next_at > now ? static_cast<int>(next_at - now) : 0;
}

void poll(unsigned int now, bool &redraw)
{
    while (active() && now >= next_at)
    {
        const unsigned int wait = run(steps[next_step++], redraw);
        next_at = now + wait;
        if (wait)
            break;
    }
    // Virtual pad changes turn into events on the next update.
    SDL_JoystickUpdate();
}

void before_swap(int width, int height)
{
    if (pending_shot.empty())
        return;
    std::vector<unsigned char> pixels(width * height * 4);
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE,
                 pixels.data());
    // GL rows run bottom up.
    std::vector<unsigned char> flipped(pixels.size());
    for (int y = 0; y < height; ++y)
    {
        memcpy(&flipped[y * width * 4],
               &pixels[(height - 1 - y) * width * 4], width * 4);
    }
    SDL_Surface *surf = SDL_CreateRGBSurfaceWithFormatFrom(flipped.data(),
        width, height, 32, width * 4, SDL_PIXELFORMAT_ABGR8888);
    if (surf)
    {
        IMG_SavePNG(surf, pending_shot.c_str());
        SDL_FreeSurface(surf);
    }
    pending_shot.clear();
}

}

#endif
#endif
