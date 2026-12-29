/**
 * @file  open_sd_card.h
 * @brief The page of the app over a card that does what the test says (fake_card.h), worked with a finger or an encoder.
 */
#pragma once

#include "apps/sd-card/domain/number_text.h"
#include "apps/sd-card/tests/fake_card.h"
#include "apps/sd-card/ui/create_screen.h"
#include "core/app/tests/fake_app_memory.h"
#include "ui_kit/tests/lvgl/app_on_page.h"
#include "ui_kit/tests/lvgl/board_of_test.h"

#include <string>
#include <vector>

namespace sd_card {

typedef std::vector<std::string> Words;

/* The labels that a person can see or scroll to, one after the other. */
inline Words words_on(lv_obj_t *object)
{
    if (lv_obj_has_flag(object, LV_OBJ_FLAG_HIDDEN)) return {};
    if (lv_obj_get_style_opa(object, LV_PART_MAIN) == LV_OPA_TRANSP) return {};
    if (lv_obj_check_type(object, &lv_label_class)) return { whole_text(object) };
    Words words;
    for (uint32_t i = 0; i < lv_obj_get_child_count(object); i++) {
        for (const std::string &word : words_on(lv_obj_get_child(object, static_cast<int32_t>(i)))) words.push_back(word);
    }
    return words;
}

class OpenPage : public AppOnPage {
public:
    explicit OpenPage(CardStorage &storage)
    {
        AppInstance app = create_screen(storage, fake_clock, memory_);
        power = app.power;
        open(std::move(app.screen));
    }
    ~OpenPage() { close(); }

    /* What stands beside this title; nothing while the row or its card is hidden. */
    std::string value(const char *title)
    {
        const Words words = words_on(page());
        for (size_t i = 0; i + 1 < words.size(); i++) {
            if (words[i] == title) return words[i + 1];
        }
        return "";
    }
    bool shows(const char *text)
    {
        for (const std::string &word : words_on(page())) {
            if (word == text) return true;
        }
        return false;
    }

    lv_obj_t *status_card() { return lv_obj_get_child(page(), 0); }
    lv_obj_t *test_card() { return lv_obj_get_child(page(), 1); }
    lv_obj_t *button(const char *verb) { return lv_obj_get_parent(find_text(page(), verb)); }
    lv_obj_t *row(const char *title) { return lv_obj_get_parent(find_text(page(), title)); }
    /* In the bar of this card; -1: there is none now. */
    static int percent_in(lv_obj_t *card)
    {
        lv_obj_t *const bar = find_widget(card, &lv_bar_class);
        return lv_obj_has_flag(bar, LV_OBJ_FLAG_HIDDEN) ? -1 : lv_bar_get_value(bar);
    }

    /* The middle of this button, once the page is scrolled to it. */
    lv_point_t place_of(const char *verb)
    {
        lv_obj_t *const widget = button(verb);
        lv_obj_scroll_to_view_recursive(widget, LV_ANIM_OFF);
        lv_area_t area;
        lv_obj_get_coords(widget, &area);
        return { (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2 };
    }

    /* With a finger. */
    void tap(const char *verb)
    {
        press(verb);
        screen.lift(screen.finger);
    }
    void press(const char *verb)
    {
        const lv_point_t place = place_of(verb);
        screen.press(screen.finger, place.x, place.y);
    }
    void turn(int16_t steps)
    {
        screen.encoder.turned = steps;
        run(300);
    }
    void press_encoder()
    {
        screen.press(screen.encoder);
        screen.lift(screen.encoder);
    }
    lv_obj_t *focused() { return lv_group_get_focused(group()); }
    bool is_in_view(lv_obj_t *widget)
    {
        lv_area_t area, whole;
        lv_obj_get_coords(widget, &area);
        lv_obj_get_coords(page(), &whole);
        return area.y1 >= whole.y1 && area.y2 <= whole.y2;
    }

    ScriptedScreen &screen = ScriptedScreen::get();
    PowerListener *power = nullptr;

private:
    static constexpr auto BUFFERS = declared_buffers(TEST_BLOCK);
    FakeAppMemory memory_{ BUFFERS };
};

struct OpenSdCard {
    explicit OpenSdCard(const FakeCard &with = FakeCard()) : card(with) {}
    void close() { app.close(); }

    FakeCard card;
    OpenPage app{ card };
};

/* For closes_properly(), which makes it without arguments. */
template <FakeCard (*MAKE)()> struct OpenWith : OpenSdCard {
    OpenWith() : OpenSdCard(MAKE()) {}
};
typedef OpenWith<a_mounted_card> OpenMounted;
typedef OpenWith<a_dead_card> OpenDead;

/* With an encoder and no touch: every row takes the focus. */
struct OpenOnPager : MadeFor<Board::Pager>, OpenSdCard {
    explicit OpenOnPager(const FakeCard &with = FakeCard()) : OpenSdCard(with) {}
};

/* Long enough for a mount or a test to come to its end, however many steps it takes. */
constexpr uint32_t ENOUGH_MS = 6000;
constexpr uint32_t LOOK_MS = 500;

}   // namespace sd_card
