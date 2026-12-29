/**
 * @file  sd_card_screen.h
 * @brief The page: the state of the card above, the test of its speed below. What takes long goes on in short steps, each
 *        after the display shows what it is at, and also while the display is dark.
 */
#pragma once

#include "apps/sd-card/application/card_work.h"
#include "core/app/app_instance.h"
#include "status_card.h"
#include "test_card.h"
#include "ui_kit/owned.h"

namespace sd_card {

class SdCardScreen final : public AppScreen, public PowerListener {
public:
    SdCardScreen(CardStorage &storage, Clock clock, const AppMemory &memory) : work_(storage, clock, memory) {}

    void build(lv_obj_t *root) override;
    void screen_off() override;
    void screen_on() override;

private:
    struct Shape {                          /* what decides which rows are there */
        bool is_mounted, has_results;
    };

    enum class Display : uint8_t {
        Behind,                             /* the last step is not on the page yet */
        NotDrawn,                           /* it is, but LVGL may not have drawn it */
        UpToDate,
    };

    static void mount_cb(void *self);
    static void test_cb(void *self);

    void mount();
    void test_or_stop();
    void look();
    void step();
    void show();
    void move_focus();
    void give_focus_back();
    void show_and_go_on();
    void go_on();

    CardWork work_;
    StatusCard status_;
    TestCard test_;
    lv_obj_t *page_ = nullptr;
    Shape shape_{ false, false };
    bool is_dark_ = false;
    lv_obj_t *waits_with_focus_ = nullptr;  /* during a mount, for the button that had it. Only compared */
    Display display_ = Display::NotDrawn;
    OwnedTimer look_timer_, step_timer_;    /* the second one stands while there is no next step */
};

}   // namespace sd_card
