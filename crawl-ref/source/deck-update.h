/**
 * @file
 * @brief Steam Deck build: updating to a newer GitHub release. The work is
 *        done by update.sh next to the game; this reads and starts it.
**/

#pragma once

#ifdef STEAM_DECK

#include <string>

namespace deck_update
{

// A packaged release. Builds from source never update.
bool is_release();

// The newest release's tag, if it's newer than this one, else "".
std::string available();

// The version to show players: "0.35.0 for Steam Deck (deck5)", from the
// upstream version and VERSION.txt. `full` keeps git's commit details in
// the upstream part, for bug reports.
std::string version_label(bool full = false);

// "downloading", "ready", "failed", or "" for the given tag.
std::string state(const std::string &tag);

// The menu entry for updating, given what available() returned: "Check for
// updates" when nothing newer is known.
std::string label(const std::string &tag);

// Selecting that entry: with no tag, ask GitHub (waits up to 10 seconds) and
// set `tag` if there's a newer release; with one, start downloading it in
// the background. Returns the entry's new label. `started` says a download
// began.
std::string select(std::string &tag, bool &started);

}

#endif
