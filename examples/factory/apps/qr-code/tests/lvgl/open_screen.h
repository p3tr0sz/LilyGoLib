/**
 * @file  open_screen.h
 * @brief A screen of the app on a page of its own, opened and closed in the order of the shell: focus, the
 *        app, the page.
 */
#pragma once

#include "apps/qr-code/tests/fake_watch.h"
#include "apps/qr-code/ui/screens.h"
#include "ui_kit/page.h"
#include "ui_kit/tests/lvgl/scripted_screen.h"

enum Row { DEVICE, WIFI, POSITION, CUSTOM };

inline lv_obj_t *find(lv_obj_t *object, const lv_obj_class_t *kind)
{
    if (lv_obj_check_type(object, kind)) return object;
    for (uint32_t i = 0; i < lv_obj_get_child_count(object); i++) {
        if (lv_obj_t *found = find(lv_obj_get_child(object, i), kind)) return found;
    }
    return nullptr;
}

class OpenScreen {
public:
    typedef std::unique_ptr<AppScreen> (*Create)(const WatchInfo &watch);

    OpenScreen(Create create, const FakeWatch &with) : watch(with)
    {
        lv_group_set_default(group());
        page_ = lv_obj_create(lv_screen_active());
        app_ = create(watch);
        app_->build(page_);
        run(50);
    }

    ~OpenScreen()
    {
        close();
        lv_group_set_default(nullptr);
    }

    void close()
    {
        if (!app_) return;
        ui_release_app_page(page_);
        app_.reset();
        lv_obj_delete(page_);
        run(500);
    }

    void pick(uint32_t row)
    {
        lv_dropdown_set_selected(templates(), row);
        lv_obj_send_event(templates(), LV_EVENT_VALUE_CHANGED, nullptr);
    }

    void run(uint32_t ms) { ScriptedScreen::get().run(ms); }
    lv_group_t *group() { return ScriptedScreen::get().group; }
    lv_obj_t *part(const lv_obj_class_t *kind) { return find(page_, kind); }
    lv_obj_t *templates() { return part(&lv_dropdown_class); }

    /* Under the code, in the first card. */
    std::string status() { return lv_label_get_text(lv_obj_get_child(lv_obj_get_child(page_, 0), -1)); }

    FakeWatch watch;

private:
    lv_obj_t *page_ = nullptr;
    std::unique_ptr<AppScreen> app_;
};

/* The address sanitizer sees every call into a screen that is gone. */
template <typename Screen, typename Prepare> bool closes_properly(Prepare prepare)
{
    const uint32_t before = lv_obj_get_child_count(lv_screen_active());
    for (int round = 0; round < 20; round++) {
        Screen screen;
        prepare(screen);
        screen.close();
        screen.close();
        if (lv_obj_get_child_count(lv_screen_active()) != before) return false;
    }
    return true;
}
