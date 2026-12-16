/**
 * @file
 * @brief Scripted virtual gamepad for testing. See gamepad-test.cc.
**/

#pragma once

#ifdef USE_TILE_LOCAL

namespace gamepad_test
{
void init();
bool active();
int ms_until_due(unsigned int now);
void poll(unsigned int now, bool &redraw);
void before_swap(int width, int height);
}

#endif
