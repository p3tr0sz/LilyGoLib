/**
 * @file  open_help.h
 * @brief The screen of the app on a page of its own, over a list of apps that the test names.
 */
#pragma once

#include "apps/help/ui/help_screen.h"
#include "ui_kit/tests/lvgl/app_on_page.h"

#include <list>
#include <string>
#include <vector>

namespace help {

constexpr char CUT_OFF[] = "Not enough memory to show all apps.";

/* What a card says, or an app is to say. */
struct Entry {
    std::string name, summary;
    bool operator==(const Entry &other) const { return name == other.name && summary == other.summary; }
};
typedef std::vector<Entry> Entries;

inline Entries many_apps(size_t count)
{
    Entries entries;
    for (size_t i = 0; i < count; i++) entries.push_back({ "App " + std::to_string(i), "What the app with the number " + std::to_string(i) + " does." });
    return entries;
}

/* The apps of a watch, whose words stay where they are. */
class Installed {
public:
    explicit Installed(const Entries &entries)
    {
        for (const Entry &entry : entries) add(entry, nullptr);
    }
    void add(const Entry &entry, bool (*is_available)())
    {
        words_.push_back({ entry, "app-" + std::to_string(words_.size()) });
        apps_.push_back({});
        AppDescription &app = apps_.back();
        app.id = words_.back().id.c_str();
        app.name = words_.back().entry.name.c_str();
        app.summary = words_.back().entry.summary.c_str();
        app.icon = "icon";
        app.create = [](const AppContext &) { return AppInstance(); };
        app.is_available = is_available;
        registry.add(app);
    }

    AppRegistry registry;

private:
    struct Words {
        Entry entry;
        std::string id;
    };
    std::list<Words> words_;
    std::list<AppDescription> apps_;
};

inline bool is_card(lv_obj_t *widget) { return !lv_obj_check_type(widget, &lv_label_class); }

/* From the top down. A card that is not whole has fewer than two labels, and comes out as empty words. */
inline Entries cards_on(lv_obj_t *page)
{
    Entries cards;
    for (uint32_t i = 0; i < lv_obj_get_child_count(page); i++) {
        lv_obj_t *const card = lv_obj_get_child(page, static_cast<int32_t>(i));
        if (!is_card(card)) continue;
        const bool is_whole = lv_obj_get_child_count(card) == 2;
        cards.push_back(is_whole ? Entry{ whole_text(lv_obj_get_child(card, 0)), whole_text(lv_obj_get_child(card, 1)) } : Entry{});
    }
    return cards;
}

/* The words under the last card. */
inline bool says_cut_off(lv_obj_t *page)
{
    lv_obj_t *const last = lv_obj_get_child(page, -1);
    return last && !is_card(last) && whole_text(last) == CUT_OFF;
}

struct OpenHelp {
    OpenHelp() : OpenHelp(many_apps(42)) {}
    explicit OpenHelp(const Entries &entries) : installed(entries) { app.open(create_help_screen(installed.registry)); }
    void close() { app.close(); }

    lv_obj_t *card(int32_t index) { return lv_obj_get_child(app.page(), index); }

    Installed installed;
    AppOnPage app;
};

}   // namespace help
