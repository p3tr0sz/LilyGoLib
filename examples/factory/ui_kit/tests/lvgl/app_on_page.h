/**
 * @file  app_on_page.h
 * @brief One screen of an app on a page of its own, opened and closed in the order of the shell: focus, the app, the
 *        page. For the LVGL tests of apps.
 */
#pragma once

#include "core/app/app_instance.h"
#include "label_text.h"
#include "lvgl_memory.h"
#include "scripted_screen.h"
#include "ui_kit/page.h"

#include <stdio.h>
#include <string>
#include <vector>

/* The first widget of this kind on `object`, which may be the one itself. */
inline lv_obj_t *find_widget(lv_obj_t *object, const lv_obj_class_t *kind)
{
    if (lv_obj_check_type(object, kind)) return object;
    for (uint32_t i = 0; i < lv_obj_get_child_count(object); i++) {
        if (lv_obj_t *found = find_widget(lv_obj_get_child(object, i), kind)) return found;
    }
    return nullptr;
}

/* The first label that was given exactly this text; it may show only the beginning of it. */
inline lv_obj_t *find_text(lv_obj_t *object, const char *text)
{
    if (lv_obj_check_type(object, &lv_label_class) && whole_text(object) == text) return object;
    for (uint32_t i = 0; i < lv_obj_get_child_count(object); i++) {
        if (lv_obj_t *found = find_text(lv_obj_get_child(object, i), text)) return found;
    }
    return nullptr;
}

/* What lies on a card or in a list, without the lines between the rows (card_dividers.h). */
inline std::vector<lv_obj_t *> rows_of(lv_obj_t *card)
{
    std::vector<lv_obj_t *> rows;
    for (uint32_t i = 0; i < lv_obj_get_child_count(card); i++) {
        lv_obj_t *const child = lv_obj_get_child(card, static_cast<int32_t>(i));
        if (!lv_obj_has_flag(child, LV_OBJ_FLAG_USER_2)) rows.push_back(child);
    }
    return rows;
}

class AppOnPage {
public:
    ~AppOnPage()
    {
        close();
        lv_group_set_default(nullptr);
    }

    /* The page stays until close(), also when build() throws. */
    void open(std::unique_ptr<AppScreen> app)
    {
        lv_group_set_default(group());
        whole_page_ = lv_obj_create(lv_screen_active());
        lv_obj_set_size(whole_page_, LV_PCT(100), LV_PCT(100));
        page_ = lv_obj_create(whole_page_);
        lv_obj_set_size(page_, LV_PCT(100), LV_PCT(100));
        lv_obj_set_flex_flow(page_, LV_FLEX_FLOW_COLUMN);       /* as the real page: no card covers another */
        lv_obj_set_user_data(page_, whole_page_);
        app_ = std::move(app);
        app_->build(page_);
        run(50);
    }

    void close()
    {
        if (!app_) return;
        ui_release_app_page(page_);
        app_.reset();
        lv_obj_delete(whole_page_);
        run(500);
    }

    void run(uint32_t ms) { ScriptedScreen::get().run(ms); }
    lv_group_t *group() { return ScriptedScreen::get().group; }
    lv_obj_t *page() { return page_; }                  /* what build() got */
    lv_obj_t *whole_page() { return whole_page_; }      /* with the sub-pages, which lie over it */
    lv_obj_t *part(const lv_obj_class_t *kind) { return find_widget(page_, kind); }

private:
    lv_obj_t *whole_page_ = nullptr, *page_ = nullptr;
    std::unique_ptr<AppScreen> app_;
};

/* What an app may leave behind: widgets on the screen or on the layers above it, timers, and memory of LVGL. */
struct LeftBehind {
    uint32_t widgets, timers;
    size_t blocks;

    static LeftBehind now()
    {
        uint32_t timers = 0;
        for (lv_timer_t *timer = lv_timer_get_next(nullptr); timer; timer = lv_timer_get_next(timer)) timers++;
        return { lv_obj_get_child_count(lv_screen_active()) + lv_obj_get_child_count(lv_layer_top())
                     + lv_obj_get_child_count(lv_layer_sys()), timers, lvgl_blocks() };
    }
};

/* Opens and closes it 20 times, each time after `prepare`, and closes it twice. The address sanitizer sees every call
 * into a screen that is gone. Memory counts from the second round on: LVGL keeps some of the first. */
template <typename Screen, typename Prepare> bool closes_properly(Prepare prepare)
{
    ScriptedScreen::get();
    LeftBehind before = LeftBehind::now();
    for (int round = 0; round < 20; round++) {
        {
            Screen screen;
            prepare(screen);
            screen.close();
            screen.close();
        }
        const LeftBehind after = LeftBehind::now();
        if (round == 0) before.blocks = after.blocks;
        if (after.widgets == before.widgets && after.timers == before.timers && after.blocks <= before.blocks) continue;
        printf("       round %d left more: %u widgets, %u timers, %zu blocks; before %u, %u, %zu\n", round,
               unsigned(after.widgets), unsigned(after.timers), after.blocks, unsigned(before.widgets),
               unsigned(before.timers), before.blocks);
        return false;
    }
    return true;
}
