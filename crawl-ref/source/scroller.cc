/**
 * @file
 * @brief Formatted scroller
**/

#include "AppHdr.h"

#include "scroller.h"
#include "stringutil.h"
#ifdef USE_TILE_LOCAL
# include "macro.h"
#endif

using namespace ui;

static vector<formatted_scroller*> open_scrollers;
static bool from_webtiles;

void formatted_scroller::add_formatted_string(const formatted_string& fs, bool new_line)
{
    contents += fs;
    if (new_line)
        contents.cprintf("\n");
    m_contents_dirty = true;
}

void formatted_scroller::add_text(const string& s, bool new_line)
{
    add_formatted_string(formatted_string::parse_string(s), new_line);
}

void formatted_scroller::add_raw_text(const string& s, bool new_line)
{
    contents.cprintf("%s%s", s.c_str(), new_line ? "\n" : "");
    m_contents_dirty = true;
}

class UIHookedScroller : public Scroller
{
public:
    UIHookedScroller(formatted_scroller &_fs) : Scroller(), fs(_fs) {};
    virtual void set_scroll(int y) override {
        if (y == m_scroll)
            return;
#ifdef USE_TILE_WEB
        tiles.json_open_object();
        tiles.json_write_bool("from_webtiles", from_webtiles);
        tiles.json_write_int("scroll", y);
        tiles.ui_state_change("formatted-scroller", 1);
#endif
        Scroller::set_scroll(y);
    };
protected:
    formatted_scroller &fs;
};

void formatted_scroller::scroll_to_end()
{
    // this needs to match the value in ui-layout.js scroller_scroll_to_line
    // (TODO: why?)
    m_scroll = numeric_limits<int32_t>::max();
    m_scroll_dirty = true;
}

int formatted_scroller::show()
{
    auto vbox = make_shared<Box>(Widget::VERT);
    vbox->set_cross_alignment(Widget::Align::STRETCH);

    if (!m_title.empty())
    {
        shared_ptr<Text> title = make_shared<Text>();
        title->set_text(m_title);
        title->set_margin_for_crt(0, 0, 1, 0);
        title->set_margin_for_sdl(0, 0, 20, 0);
        auto title_hbox = make_shared<Box>(Widget::HORZ);
#ifdef USE_TILE_LOCAL
        title_hbox->set_main_alignment(Widget::Align::CENTER);
#endif
        title_hbox->add_child(std::move(title));
        vbox->add_child(std::move(title_hbox));
    }

#ifdef USE_TILE_LOCAL
    if (!(m_flags & FS_PREWRAPPED_TEXT))
        vbox->max_size().width = tiles.get_crt_font()->char_width()*80;
#endif

    m_scroller = make_shared<UIHookedScroller>(*this);
#ifndef USE_TILE_LOCAL // ensure CRT scroller uses full height
    m_scroller->expand_v = true;
#endif
    auto text = make_shared<Text>();
    formatted_string c = formatted_string::parse_string(contents.to_colour_string(LIGHTGRAY));
    text->set_text(c);
    text->set_highlight_pattern(highlight, true);
    text->set_wrap_text(!(m_flags & FS_PREWRAPPED_TEXT));
    m_scroller->set_child(text);
    vbox->add_child(m_scroller);

    if (!m_more.empty())
    {
        shared_ptr<Text> more = make_shared<Text>();
        more = make_shared<Text>();
        more->set_text(m_more);
        more->set_margin_for_crt(1, 0, 0, 0);
        more->set_margin_for_sdl(20, 0, 0, 0);
        vbox->add_child(std::move(more));
    }

    auto popup = make_shared<ui::Popup>(vbox);

    m_contents_dirty = false;
    bool done = false;
    popup->on_keydown_event([&done, &text, this](const KeyEvent& ev) {
#ifdef USE_TILE_LOCAL
        if (ev.key() == PICK_KEY)
        {
            // The controller: list the page's key choices, and press the
            // one picked.
            const auto choices = key_choices();
            if (choices.empty())
                return true;
            Menu pick(MF_SINGLESELECT | MF_ARROWS_SELECT | MF_INIT_HOVER
                      | MF_ALLOW_FORMATTING);
            pick.set_title(new MenuEntry("Choose", MEL_TITLE));
            for (const auto &choice : choices)
            {
                // Shown as "A - Overview", and the key picks it too.
                auto me = new MenuEntry(choice.second, MEL_ITEM, 1,
                                        choice.first);
                me->data = reinterpret_cast<void *>(
                    static_cast<intptr_t>(choice.first));
                pick.add_entry(me);
            }
            const auto chosen = pick.show();
            if (!chosen.empty())
            {
                macro_buf_add(static_cast<int>(
                    reinterpret_cast<intptr_t>(chosen[0]->data)));
            }
            return true;
        }
#endif
        m_lastch = ev.key();
        const maybe_bool pkey_result = process_key(m_lastch);
        // done = !process_key(m_lastch);
        if (m_contents_dirty)
        {
            m_contents_dirty = false;
            text->set_text(contents);
#ifdef USE_TILE_WEB
            tiles.json_open_object();
            tiles.json_write_string("text", contents.to_colour_string(LIGHTGRAY));
            tiles.json_write_string("highlight", highlight);
            tiles.ui_state_change("formatted-scroller", 0);
#endif
        }
        if (m_scroll_dirty)
        {
            m_scroll_dirty = false;
            m_scroller->set_scroll(m_scroll);
        }
        if (!pkey_result)
            return done = true;
        else if (pkey_result == maybe_bool::maybe)
        {
            if (m_scroller->on_event(ev))
                return true;
            // only check easy exit if `process_key` hasn't intercepted the key
            if (m_flags & FS_EASY_EXIT)
                return done = true;
        }
        // key either not processed at all, or `process_key` returned true
        return true;
    });

#ifdef USE_TILE_WEB
    tiles.json_open_object();
    tiles.json_write_string("tag", m_tag);
    tiles.json_write_string("text", contents.to_colour_string(LIGHTGRAY));
    tiles.json_write_string("highlight", highlight);
    tiles.json_write_string("more", m_more.to_colour_string(LIGHTGRAY));
    tiles.json_write_string("title", m_title.to_colour_string(LIGHTGRAY));
    tiles.json_write_bool("easy_exit", m_flags & FS_EASY_EXIT);
    tiles.json_write_bool("start_at_end", m_flags & FS_START_AT_END);
    tiles.push_ui_layout("formatted-scroller", 2);
    popup->on_layout_pop([](){ tiles.pop_ui_layout(); });
#endif

    if (m_flags & FS_START_AT_END)
        scroll_to_end();

#ifdef USE_TILE_LOCAL
    m_popup = popup.get();
#endif
    open_scrollers.push_back(this);
    if (m_scroll_dirty)
    {
        m_scroll_dirty = false;
        m_scroller->set_scroll(m_scroll);
    }

    ui::run_layout(std::move(popup), done);
    open_scrollers.pop_back();

    return m_lastch;
}

// true: key was processed, keep UI open
// false: key was processed, close UI
// maybe: key was not processed
// (the polarity is awkwardly opposite how this is used and derived here, but
// we keep it this way because all process_key functions in crawl have the
// same meanings for T/F)
maybe_bool formatted_scroller::process_key(int ch)
{
    // most keyhandling is in the scroller event handling, not here
    return ui::key_exits_popup(ch, true) ? false : maybe_bool::maybe;
}

void formatted_scroller::set_scroll(int y)
{
    if (from_webtiles)
        m_scroller->set_scroll(y);
    else
    {
        m_scroll = y;
        m_scroll_dirty = true;
    }
}

#ifdef USE_TILE_LOCAL
formatted_scroller *formatted_scroller::top_open()
{
    if (open_scrollers.empty())
        return nullptr;
    formatted_scroller *top = open_scrollers.back();
    return top->m_popup && ui::top_layout().get() == top->m_popup ? top
                                                                    : nullptr;
}

// A key as the text writes it: one printable character.
static int _choice_key(const string &s)
{
    return s.size() == 1 && s[0] > ' ' && s[0] < 127 ? s[0] : 0;
}

vector<pair<int, string>> formatted_scroller::key_choices() const
{
    if (!m_key_choices)
        return {};
    // Choices at a line start (the first column), then the rest (later
    // columns), so the list reads down each column.
    vector<pair<int, string>> out, later;
    // Text runs with their colour, split at line ends.
    vector<pair<string, int>> runs;
    int colour = LIGHTGREY;
    for (const auto &op : contents.ops)
    {
        if (op.type == FSOP_COLOUR)
            colour = op.colour;
        else if (op.type == FSOP_TEXT)
        {
            string::size_type from = 0;
            while (from <= op.text.size())
            {
                const auto nl = op.text.find('\n', from);
                const string part = op.text.substr(from,
                    nl == string::npos ? string::npos : nl - from);
                if (!part.empty())
                    runs.emplace_back(part, colour);
                if (nl == string::npos)
                    break;
                runs.emplace_back("\n", -1);
                from = nl + 1;
            }
        }
    }
    auto add = [&](int key, string label, bool first_column)
    {
        label = trimmed_string(label);
        if (!key || label.empty())
            return;
        for (const auto *list : { &out, &later })
            for (const auto &c : *list)
                if (c.first == key)
                    return;
        (first_column ? out : later).emplace_back(key, label);
    };
    for (size_t i = 0; i + 1 < runs.size(); ++i)
    {
        // A key: short, white, at a line start or after a space.
        const string &k = runs[i].first;
        if (runs[i].second != WHITE || k.size() != 1)
            continue;
        const bool line_start = i == 0 || runs[i - 1].first == "\n";
        const bool starts = line_start || ends_with(runs[i - 1].first, " ");
        const int key = _choice_key(k);
        if (!starts || !key)
            continue;
        // Its label: the plain text after it, up to the next key or the
        // line end, without the ":" or "." between.
        const string &after = runs[i + 1].first;
        if (runs[i + 1].second == WHITE || after.empty()
            || (after[0] != ':' && after[0] != '.' && after[0] != ' '))
        {
            continue;
        }
        const auto text_at = after.find_first_not_of(":. ");
        if (text_at == string::npos)
            continue;
        string label = after.substr(text_at);
        // Two columns share a line: the label ends where wide space starts.
        const auto gap = label.find("   ");
        if (gap != string::npos)
            label = label.substr(0, gap);
        add(key, label, line_start);
    }
    out.insert(out.end(), later.begin(), later.end());
    return out;
}
#endif

#ifdef USE_TILE_WEB
void recv_formatted_scroller_scroll(int line)
{
    if (open_scrollers.size() == 0)
        return;
    formatted_scroller *scroller = open_scrollers.back();
    from_webtiles = true;
    scroller->set_scroll(line);
    from_webtiles = false;
    // XXX: since the scroll event from webtiles is not delivered by the event
    // pumping loop in ui::pump_events, the UI system won't automatically draw
    // any changes for console spectators, so we need to force a redraw here.
    ui::force_render();
}
#endif
