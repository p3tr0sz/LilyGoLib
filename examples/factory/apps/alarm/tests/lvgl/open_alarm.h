/**
 * @file  open_alarm.h
 * @brief The app on a page of its own, worked with a finger, over alarms that ring when the test says so.
 */
#pragma once

#include "apps/alarm/tests/fake_alarms.h"
#include "apps/alarm/ui/create_screen.h"
#include "ui_kit/cards.h"
#include "ui_kit/tests/lvgl/app_on_page.h"
#include "ui_kit/tests/lvgl/back_button.h"

#include <initializer_list>
#include <string>
#include <vector>

namespace alarms {

typedef std::vector<std::string> Words;

/* The labels that are not hidden and not empty, one after the other. */
inline Words words_on(lv_obj_t *object)
{
    if (lv_obj_has_flag(object, LV_OBJ_FLAG_HIDDEN)) return {};
    if (lv_obj_check_type(object, &lv_label_class)) return whole_text(object).empty() ? Words{} : Words{ whole_text(object) };
    Words words;
    for (uint32_t i = 0; i < lv_obj_get_child_count(object); i++) {
        for (const std::string &word : words_on(lv_obj_get_child(object, i))) words.push_back(word);
    }
    return words;
}

inline std::string joined(const Words &words)
{
    std::string text;
    for (const std::string &word : words) text += (text.empty() ? "" : " ") + word;
    return text;
}

class OpenApp : public AppOnPage {
public:
    static constexpr uint32_t SLIDE_MS = 300, REFRESH_MS = 550, TOAST_MS = 2000, HOLD_MS = 1500;
    static constexpr int64_t TEN_NINE = 20000 * 86400LL + 10 * 3600 + 9 * 60;

    explicit OpenApp(FakeAlarms &alarms)
    {
        AppInstance app = create_screen(AlarmEditing(alarms, []() -> std::optional<int64_t> { return TEN_NINE; }));
        power = app.power;
        open(std::move(app.screen));
    }
    ~OpenApp()
    {
        close();
        run(TOAST_MS);
    }

    /* The list: the snoozed one and the alarms, each in a line, or "No alarms". */
    Words list()
    {
        Words lines;
        for (uint32_t i = 0; i < lv_obj_get_child_count(list_box()); i++) {
            const std::string line = joined(words_on(lv_obj_get_child(list_box(), static_cast<int32_t>(i))));
            if (!line.empty()) lines.push_back(line);
        }
        return lines;
    }
    lv_obj_t *list_box() { return lv_obj_get_child(page(), 0); }
    lv_obj_t *snooze_pill() { return lv_obj_get_child(list_box(), 0); }
    lv_obj_t *cancel_button() { return lv_obj_get_child(snooze_pill(), -1); }
    lv_obj_t *row(size_t slot) { return lv_obj_get_child(list_box(), static_cast<int32_t>(slot) + 1); }
    lv_obj_t *plus() { return lv_obj_get_parent(find_text(page(), LV_SYMBOL_PLUS)); }
    bool shows_plus() { return joined(words_on(lv_obj_get_child(page(), 1))) == LV_SYMBOL_PLUS; }

    /* The pages over it, from the first one, without those that are leaving. */
    lv_obj_t *page_over(int32_t number)
    {
        lv_obj_t *over = whole_page();
        for (int32_t i = 0; i <= number; i++) {
            over = lv_obj_get_child_count(over) > (i ? CHILDREN_OF_A_PAGE : 1) ? lv_obj_get_child(over, -1) : nullptr;
            if (!over) return nullptr;
        }
        return over;
    }
    lv_obj_t *alarm_page() { return page_over(0); }
    lv_obj_t *second_page() { return page_over(1); }

    /* With a finger, once the page is scrolled to it, and only as far as that takes. */
    void tap(lv_obj_t *widget)
    {
        press(widget);
        ScriptedScreen::get().lift(ScriptedScreen::get().finger);
    }
    void press(lv_obj_t *widget)
    {
        lv_obj_scroll_to_view_recursive(widget, LV_ANIM_OFF);
        lv_area_t area;
        lv_obj_get_coords(widget, &area);
        ScriptedScreen::get().press(ScriptedScreen::get().finger, (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2);
    }
    void tap_and_wait(lv_obj_t *widget)
    {
        tap(widget);
        run(SLIDE_MS);
    }
    void hold(lv_obj_t *widget)
    {
        press(widget);
        run(HOLD_MS);
        ScriptedScreen::get().lift(ScriptedScreen::get().finger);
        run(SLIDE_MS);
    }
    void back()
    {
        go_back();
        run(SLIDE_MS);
    }

    void open_row(size_t slot) { tap_and_wait(row(slot)); }
    lv_obj_t *row_with(lv_obj_t *page, const char *title) { return lv_obj_get_parent(find_text(page, title)); }
    lv_obj_t *alarm_switch() { return find_widget(alarm_page(), &lv_switch_class); }
    bool is_switch_on() { return lv_obj_has_state(alarm_switch(), LV_STATE_CHECKED); }
    void tap_switch() { tap(lv_obj_get_parent(alarm_switch())); }
    std::string value(const char *title) { return whole_text(ui_row_control(row_with(alarm_page(), title))); }
    lv_obj_t *bin() { return lv_obj_get_parent(find_text(alarm_page(), LV_SYMBOL_TRASH)); }

    lv_obj_t *wheel(lv_obj_t *page, int32_t number)
    {
        return lv_obj_get_child_by_type(lv_obj_get_parent(find_widget(page, &lv_roller_class)), number, &lv_roller_class);
    }
    std::string wheels(lv_obj_t *page)
    {
        return std::to_string(lv_roller_get_selected(wheel(page, 0))) + ":" + std::to_string(lv_roller_get_selected(wheel(page, 1)));
    }
    /* On the page with wheels that is on top. */
    void pick(lv_obj_t *page, uint32_t hour, uint32_t minute)
    {
        lv_roller_set_selected(wheel(page, 0), hour, LV_ANIM_OFF);
        lv_roller_set_selected(wheel(page, 1), minute, LV_ANIM_OFF);
        tap_and_wait(lv_obj_get_parent(find_text(page, LV_SYMBOL_OK)));
    }
    void pick_time(uint32_t hour, uint32_t minute)
    {
        tap_and_wait(row_with(alarm_page(), "Time"));
        pick(second_page(), hour, minute);
    }
    void open_repeat() { tap_and_wait(row_with(alarm_page(), "Repeat")); }

    /* The one toast that is there; "" without any. */
    std::string toast()
    {
        const uint32_t count = lv_obj_get_child_count(lv_layer_top());
        return count ? joined(words_on(lv_obj_get_child(lv_layer_top(), static_cast<int32_t>(count) - 1))) : "";
    }

    PowerListener *power = nullptr;

private:
    static constexpr uint32_t CHILDREN_OF_A_PAGE = 3;       /* bar, line, content */
};

struct OpenAlarm {
    explicit OpenAlarm(std::initializer_list<std::optional<Alarm>> slots = {}) : alarms(with(slots)), app(alarms) {}
    void close() { app.close(); }

    static FakeAlarms with(std::initializer_list<std::optional<Alarm>> slots)
    {
        FakeAlarms alarms;
        size_t slot = 0;
        for (const std::optional<Alarm> &alarm : slots) alarms.slots[slot++] = alarm;
        return alarms;
    }

    /* As the service does it while the page is open. */
    void ring_and_snooze(size_t slot)
    {
        alarms.ring_and_snooze(slot);
        app.run(OpenApp::REFRESH_MS);
    }

    FakeAlarms alarms;
    OpenApp app;
};

}   // namespace alarms
