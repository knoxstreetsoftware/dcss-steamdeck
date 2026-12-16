#include "catch_amalgamated.hpp"

#include "AppHdr.h"

#include "cio.h"
#include "defines.h"
#include "gamepad-map.h"

using namespace gamepad;

static const context all_contexts[] =
{
    context::map, context::target, context::levelmap, context::menu,
    context::multimenu, context::popup, context::prompt, context::yesno,
    context::more, context::panel, context::title,
};

TEST_CASE("Stick directions", "[gamepad]")
{
    // y runs downward, as SDL reports it.
    REQUIRE(stick_direction(0, -1, 0.5) == DIR_UP);
    REQUIRE(stick_direction(1, 0, 0.5) == DIR_RIGHT);
    REQUIRE(stick_direction(0, 1, 0.5) == DIR_DOWN);
    REQUIRE(stick_direction(-1, 0, 0.5) == DIR_LEFT);
    REQUIRE(stick_direction(0.7, -0.7, 0.5) == DIR_UP_RIGHT);
    REQUIRE(stick_direction(0.7, 0.7, 0.5) == DIR_DOWN_RIGHT);
    REQUIRE(stick_direction(-0.7, 0.7, 0.5) == DIR_DOWN_LEFT);
    REQUIRE(stick_direction(-0.7, -0.7, 0.5) == DIR_UP_LEFT);
    // 20 degrees off up is still up; 25 degrees is a diagonal.
    REQUIRE(stick_direction(0.34, -0.94, 0.5) == DIR_UP);
    REQUIRE(stick_direction(0.42, -0.9, 0.5) == DIR_UP_RIGHT);
    // Inside the dead zone nothing happens.
    REQUIRE(stick_direction(0.2, 0.2, 0.5) == DIR_NONE);
}

TEST_CASE("D-pad chords make diagonals", "[gamepad]")
{
    REQUIRE(combine_dpad(DIR_UP, DIR_RIGHT) == DIR_UP_RIGHT);
    REQUIRE(combine_dpad(DIR_RIGHT, DIR_UP) == DIR_UP_RIGHT);
    REQUIRE(combine_dpad(DIR_DOWN, DIR_LEFT) == DIR_DOWN_LEFT);
    REQUIRE(combine_dpad(DIR_LEFT, DIR_UP) == DIR_UP_LEFT);
    REQUIRE(combine_dpad(DIR_DOWN, DIR_RIGHT) == DIR_DOWN_RIGHT);
    // Opposites can't combine: the later press wins.
    REQUIRE(combine_dpad(DIR_UP, DIR_DOWN) == DIR_DOWN);
    REQUIRE(combine_dpad(DIR_LEFT, DIR_LEFT) == DIR_LEFT);
}

TEST_CASE("Direction keys per context", "[gamepad]")
{
    REQUIRE(direction_key(context::map, DIR_UP, false) == CK_UP);
    REQUIRE(direction_key(context::map, DIR_UP, true) == CK_SHIFT_UP);
    REQUIRE(direction_key(context::map, DIR_DOWN_LEFT, false) == CK_END);
    REQUIRE(direction_key(context::map, DIR_DOWN_LEFT, true) == CK_SHIFT_END);
    REQUIRE(direction_key(context::target, DIR_UP_RIGHT, true) == CK_PGUP);
    // Menus would page or jump on diagonal keys, so they get none.
    REQUIRE(direction_key(context::menu, DIR_UP_RIGHT, false) == GP_NONE);
    REQUIRE(direction_key(context::menu, DIR_LEFT, false) == CK_LEFT);
    REQUIRE(direction_key(context::more, DIR_UP, false) == GP_NONE);
    REQUIRE(direction_key(context::map, DIR_NONE, false) == GP_NONE);
}

TEST_CASE("B leaves every screen", "[gamepad]")
{
    for (context ctx : all_contexts)
    {
        if (ctx == context::map)
            continue;
        const int key = key_for(ctx, LAYER_BASE, button::b);
        INFO("context " << static_cast<int>(ctx));
        REQUIRE(key != GP_NONE);
        REQUIRE((key == ESCAPE || key == 'N' || key == GP_PANEL_OFF));
    }
}

TEST_CASE("No single button saves, quits or leaves the game", "[gamepad]")
{
    static const button buttons[] =
    {
        button::a, button::b, button::x, button::y, button::lb, button::rb,
        button::back, button::start, button::l3, button::r3,
        button::up, button::down, button::left, button::right,
    };
    for (int l = 0; l < LAYER_COUNT; ++l)
        for (button b : buttons)
        {
            const int key = key_for(context::map, static_cast<layer>(l), b);
            INFO("layer " << l << " button " << button_name(b));
            REQUIRE(key != 'S');
            REQUIRE(key != CONTROL('S'));
            REQUIRE(key != CONTROL('Q'));
        }
}

TEST_CASE("Trigger layers only change the map", "[gamepad]")
{
    for (context ctx : all_contexts)
    {
        if (ctx == context::map)
            continue;
        REQUIRE(key_for(ctx, LAYER_LT, button::a)
                == key_for(ctx, LAYER_BASE, button::a));
        REQUIRE(key_for(ctx, LAYER_RT, button::b)
                == key_for(ctx, LAYER_BASE, button::b));
    }
    REQUIRE(key_for(context::map, LAYER_LT, button::a)
            != key_for(context::map, LAYER_BASE, button::a));
}

TEST_CASE("Every mapped button has a label, and every screen a legend",
          "[gamepad]")
{
    for (context ctx : all_contexts)
    {
        REQUIRE(!legend(ctx, LAYER_BASE, false).empty());
        for (int b = 0; b < static_cast<int>(button::count); ++b)
        {
            const button btn = static_cast<button>(b);
            const bool mapped = key_for(ctx, LAYER_BASE, btn) != GP_NONE;
            // --more-- takes any button, without a label for each.
            if (ctx == context::more)
                continue;
            INFO("button " << button_name(btn));
            REQUIRE(mapped == !label_for(ctx, LAYER_BASE, btn).empty());
        }
    }
}

TEST_CASE("Special keys are recognised", "[gamepad]")
{
    REQUIRE(is_special(GP_INTERACT));
    REQUIRE(is_special(GP_REST));
    REQUIRE(is_special(GP_KEYBOARD));
    REQUIRE(is_special(GP_CONFIRM));
    REQUIRE(is_special(GP_PANEL_NEXT));
    REQUIRE(!is_special(GP_NONE));
    REQUIRE(!is_special(CK_UP));
    REQUIRE(!is_special('a'));
    REQUIRE(!is_special(ESCAPE));
}
