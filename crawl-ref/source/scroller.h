/**
 * @file
 * @brief Formatted scroller
**/

#pragma once

#include "menu.h"
#include "ui.h"
#include "maybe-bool.h"

enum FSFlag {
    FS_START_AT_END = 0x01,
    FS_PREWRAPPED_TEXT = 0x02,
    FS_EASY_EXIT = 0x04,
};

class formatted_scroller
{
public:
    formatted_scroller(int flags, const string& text = "")
        : m_lastch(0), m_flags(0x0), m_scroll(0)
    {
        m_flags = flags;
        add_text(text);
    };
    formatted_scroller(const string& text = "") : formatted_scroller(0, text) {};

    virtual void add_formatted_string(const formatted_string& s, bool new_line = false);
    virtual void add_text(const string& s, bool new_line = false);
    virtual void add_raw_text(const string& s, bool new_line = false);

    virtual int show();
    int get_lastch() { return m_lastch; }

    void set_tag(const string& tag) { m_tag = tag; }

    void set_more() { m_more.clear(); }
    void set_more(formatted_string more) { m_more = std::move(more); }

    void set_title() { m_title.clear(); };
    void set_title(formatted_string title) { m_title = std::move(title); };

    void scroll_to_end();
    void set_scroll(int y);

    const formatted_string& get_contents() { return contents; };

#ifdef USE_TILE_LOCAL
    // For the controller: the key choices the text offers, read from lines
    // like "<w>?</w>: List of commands" or "<w>A</w>.  Overview" (a short
    // white key, then its label). Keys with labels, in order.
    vector<pair<int, string>> key_choices() const;

    // The scroller on top of the screen, if a scroller is on top.
    static formatted_scroller *top_open();

    // Sent by the controller to list key_choices() to pick from.
    static const int PICK_KEY = CK_F12;
#endif

    string highlight;

protected:

    formatted_string contents;
    string m_tag;
    formatted_string m_title;
    formatted_string m_more;
    int m_lastch;
    int m_flags;
    int m_scroll;

    bool m_contents_dirty, m_scroll_dirty;

    virtual maybe_bool process_key(int keyin);
    shared_ptr<ui::Scroller> m_scroller;
#ifdef USE_TILE_LOCAL
    ui::Popup *m_popup = nullptr;
    // Set by screens whose keys pick pages (help), so the controller's X
    // can list them. Off elsewhere: most text names game commands.
    bool m_key_choices = false;
#endif
};

void recv_formatted_scroller_scroll(int line);
