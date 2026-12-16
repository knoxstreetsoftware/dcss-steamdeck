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

#include "initfile.h"
#include "stringutil.h"
#include "syscalls.h"
#include "version.h"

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

std::string label(const std::string &tag)
{
    if (tag.empty())
        return "Check for updates";
    const std::string st = state(tag);
    if (st == "downloading")
        return "Downloading " + tag + "...";
    if (st == "ready")
        return "Update ready: restart the game";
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

std::string select(std::string &tag, bool &started)
{
    started = false;
    if (!tag.empty())
    {
        started = _start(tag);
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
