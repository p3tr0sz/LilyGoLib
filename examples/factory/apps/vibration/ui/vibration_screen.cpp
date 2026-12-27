#include "vibration_screen.h"

#include "ui_kit/cards.h"
#include "ui_kit/labels.h"
#include "ui_kit/level_row.h"
#include "ui_kit/made.h"
#include "ui_kit/toast.h"

namespace vibration {

namespace {

class VibrationScreen final : public AppScreen {
public:
    VibrationScreen(Haptics &haptics, const char *note) : haptics_(haptics), note_(note) {}

    void build(lv_obj_t *root) override;

private:
    static void play_cb(lv_event_t *event);
    void choose(int32_t effect);

    Haptics &haptics_;
    const char *const note_;
    LevelRow effect_{ { [this](int32_t effect) { haptics_.try_tap_effect(effect); },
                        [this](int32_t effect) { choose(effect); } } };
};

void VibrationScreen::build(lv_obj_t *root)
{
    lv_obj_t *const card = ui_made(ui_create_card(root, "Tap feel"));
    effect_.build(card, LV_SYMBOL_BELL, "Effect", { FIRST_TAP_EFFECT, LAST_TAP_EFFECT }, haptics_.tap_effect());
    /* Not ui_create_action_pill(): the encoder of the pager does not reach a pill. */
    lv_obj_t *const row = ui_made(ui_create_card_button(card, LV_SYMBOL_PLAY, "Preview", "Play", nullptr));
    lv_obj_add_event_cb(lv_obj_get_child(row, -1), play_cb, LV_EVENT_CLICKED, this);
    ui_made(ui_create_note(root, note_));
}

void VibrationScreen::play_cb(lv_event_t *event)
{
    static_cast<VibrationScreen *>(lv_event_get_user_data(event))->haptics_.play_tap_effect_although_off();
}

void VibrationScreen::choose(int32_t effect)
{
    if (!haptics_.choose_tap_effect(effect)) ui_toast("The effect was not saved");
}

}   // namespace

std::unique_ptr<AppScreen> create_vibration_screen(Haptics &haptics, const char *note)
{
    return std::make_unique<VibrationScreen>(haptics, note);
}

}   // namespace vibration
