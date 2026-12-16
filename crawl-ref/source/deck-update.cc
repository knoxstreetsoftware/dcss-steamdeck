/**
 * @file
 * @brief Steam Deck build: updating to a newer release. See deck-update.h.
**/

#include "AppHdr.h"

#ifdef STEAM_DECK

#include "deck-update.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <unistd.h>

#include "initfile.h"
#include "stringutil.h"
#include "syscalls.h"
#include "version.h"
#ifdef USE_TILE_LOCAL
# include "windowmanager.h"
#endif

namespace deck_update
{

static std::string _first_line(const std::string &path)
{
    FILE *f = fopen_u(path.c_str(), "r");
    if (!f)
        return "";
    char buf[128] = "";
    const bool ok = fgets(buf, sizeof buf, f);
    fclose(f);
    return ok ? trimmed_string(buf) : "";
}

bool is_release()
{
    // No VERSION.txt, or a version with a commit hash: built from source.
    const std::string current = _first_line("VERSION.txt");
    return !current.empty() && current.find("-g") == std::string::npos;
}

std::string version_label(bool full)
{
    std::string label = full ? Version::Long : Version::Short;
    const std::string tag = _first_line("VERSION.txt");
    std::string ours;
    const std::string upstream = std::string("v") + Version::Short + "-";
    if (tag.empty())
        ours = "built from source";
    else if (tag.compare(0, upstream.size(), upstream) == 0)
        ours = tag.substr(upstream.size());
    else
        ours = tag[0] == 'v' ? tag.substr(1) : tag;
    return label + " for Steam Deck (" + ours + ")";
}

std::string available()
{
    // The launcher and update.sh --check save the newest release's tag.
    const std::string current = _first_line("VERSION.txt");
    const std::string latest
        = _first_line(deck_file_path("latest-release.txt"));
    // Only newer releases: v0.35.0-deck10 is after v0.35.0-deck9.
    if (!is_release() || latest.empty()
        || strverscmp(latest.c_str(), current.c_str()) <= 0)
    {
        return "";
    }
    for (char c : latest)
        if (!isalnum(c) && c != '.' && c != '-')
            return "";
    return latest;
}

std::string state(const std::string &tag)
{
    // update.sh writes "downloading TAG", "ready TAG" or "failed TAG".
    const std::string status
        = _first_line(deck_file_path("update-status.txt"));
    const std::string::size_type sp = status.find(' ');
    if (tag.empty() || sp == std::string::npos
        || status.substr(sp + 1) != tag)
    {
        return "";
    }
    return status.substr(0, sp);
}

bool ready(const std::string &tag)
{
    return state(tag) == "ready";
}

std::string label(const std::string &tag)
{
    if (tag.empty())
        return "Check for updates";
    const std::string st = state(tag);
    if (st == "downloading")
        return "Downloading " + tag + "...";
    if (st == "ready")
        return "Update ready: select to restart";
    if (st == "failed")
        return "Update failed. Select to try again";
    return "Update to " + tag;
}

static bool _start(const std::string &tag)
{
    const std::string st = state(tag);
    if (st == "downloading" || st == "ready")
        return false;
    // available() checked the tag is letters, digits, dots and dashes.
    const std::string cmd
        = "setsid ./update.sh '" + tag + "' > /dev/null 2>&1 &";
    if (system(cmd.c_str()) != 0)
        return false;
    // Write the status here too, so the entry shows it straight away.
    if (FILE *f = fopen_u(deck_file_path("update-status.txt").c_str(), "w"))
    {
        fprintf(f, "downloading %s\n", tag.c_str());
        fclose(f);
    }
    return true;
}

static std::function<void()> watcher;
static std::string watched_state;

static unsigned int _tick(unsigned int, void *)
{
    if (!watcher)
        return 0;
    // The tag doesn't matter here: any change of the status file counts.
    const std::string now = _first_line(deck_file_path("update-status.txt"));
    if (now != watched_state)
    {
        watched_state = now;
        watcher();
    }
#ifdef USE_TILE_LOCAL
    // One-shot timers; ask again while the download runs.
    if (watcher && starts_with(now, "downloading") && wm)
        wm->set_timer(1000, &_tick);
#endif
    return 0;
}

void watch(std::function<void()> changed)
{
    watcher = changed;
    if (!watcher)
        return;
    watched_state = _first_line(deck_file_path("update-status.txt"));
#ifdef USE_TILE_LOCAL
    if (starts_with(watched_state, "downloading") && wm)
        wm->set_timer(1000, &_tick);
#endif
}

static bool restart_requested = false;

void restart_on_exit()
{
    restart_requested = true;
}

bool restart_pending()
{
    return restart_requested;
}

void maybe_restart()
{
    if (!restart_requested)
        return;
    restart_requested = false;
    // The game runs from its own folder; the launcher swaps in the update
    // and starts the game again, in this same process.
    // A test's controller script is for one run, not the restarted game.
    unsetenv("CRAWL_GAMEPAD_SCRIPT");
    execl("./dcss-deck.sh", "dcss-deck.sh", static_cast<char *>(nullptr));
}

std::string select(std::string &tag, bool &started)
{
    started = false;
    if (!tag.empty())
    {
        started = _start(tag);
        if (started)
            watch(watcher);
        return label(tag);
    }
    const bool checked = system("./update.sh --check > /dev/null 2>&1") == 0;
    tag = available();
    if (!tag.empty())
        return label(tag);
    return checked ? "Up to date. Select to check again"
                   : "Couldn't check. Select to try again";
}

}

#endif
