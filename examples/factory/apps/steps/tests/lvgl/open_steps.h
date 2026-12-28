/**
 * @file  open_steps.h
 * @brief The screen of the app on a page of its own, over a counter whose numbers the test sets.
 */
#pragma once

#include "apps/steps/ui/create_screen.h"
#include "ui_kit/tests/lvgl/app_on_page.h"

#include <string>
#include <vector>

namespace steps {

constexpr int32_t A_SUNDAY = 20450;
constexpr uint32_t TOAST_GOES_MS = 3000;

class FakeCounter final : public StepCounter {
public:
    bool is_on() const override { return on; }
    bool switch_on() override
    {
        on = true;
        times_switched_on++;
        return can_save;
    }
    bool switch_off() override { return true; }
    std::optional<uint32_t> today() override
    {
        times_asked++;
        return on ? number : std::nullopt;
    }
    std::optional<LastDays> last_days() override { return days; }
    void poll() override {}
    void watch_was_asleep() override {}
    bool save_now() override { return true; }

    /* The last one is today, a Sunday. */
    void has(const std::vector<std::optional<uint32_t>> &counts)
    {
        days = LastDays{ A_SUNDAY, {} };
        for (size_t i = 0; i < counts.size(); i++) days->steps[LastDays::COUNT - counts.size() + i] = counts[i];
        number = counts.back();
    }

    bool on = true, can_save = true;
    int times_switched_on = 0, times_asked = 0;
    std::optional<uint32_t> number = 0;
    std::optional<LastDays> days;
};

inline bool is_seen(lv_obj_t *widget) { return widget && lv_obj_is_visible(widget); }

/* The app opened over `counter`, which goes on when it closes. */
class OpenApp : public AppOnPage {
public:
    explicit OpenApp(FakeCounter &counter)
    {
        AppInstance app = create_screen(counter);
        power = app.power;
        open(std::move(app.screen));
    }

    lv_obj_t *today() { return lv_obj_get_child(page(), 0); }
    lv_obj_t *days() { return lv_obj_get_child(page(), 1); }
    lv_obj_t *button() { return part(&lv_button_class); }
    lv_obj_t *day(size_t index) { return lv_obj_get_child(days(), static_cast<int32_t>(index)); }
    lv_obj_t *bar(size_t index) { return find_widget(day(index), &lv_bar_class); }

    std::string number() { return is_seen(today()) ? lv_label_get_text(today()) : ""; }
    /* "Sun 5000", from the top down. */
    std::vector<std::string> rows()
    {
        std::vector<std::string> rows;
        for (size_t i = 0; is_seen(days()) && i < lv_obj_get_child_count(days()); i++) {
            rows.push_back(std::string(lv_label_get_text(lv_obj_get_child(day(i), 0))) + " "
                           + lv_label_get_text(lv_obj_get_child(day(i), 2)));
        }
        return rows;
    }
    std::vector<int32_t> fills()
    {
        std::vector<int32_t> fills;
        for (size_t i = 0; i < LastDays::COUNT; i++) fills.push_back(lv_bar_get_value(bar(i)));
        return fills;
    }

    void tap_button()
    {
        lv_area_t area;
        lv_obj_get_coords(button(), &area);
        ScriptedScreen &screen = ScriptedScreen::get();
        screen.press(screen.finger, (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2);
        screen.lift(screen.finger);
        run(50);
    }

    PowerListener *power = nullptr;
};

struct OpenSteps {
    OpenSteps() : OpenSteps(FakeCounter{}) {}
    explicit OpenSteps(const FakeCounter &with) : counter(with) {}
    void close() { app.close(); }

    FakeCounter counter;
    OpenApp app{ counter };
};

}   // namespace steps
