#include "status_card.h"

#include "apps/sd-card/domain/number_text.h"
#include "ui_kit/cards.h"
#include "ui_kit/made.h"

#include <cstdio>

namespace sd_card {

static const char *text_of(const CardWork &work)
{
    if (work.card().is_mounted) return "Mounted";
    if (work.card().slot == SlotState::Empty) return "No card";
    return work.has_failed() ? "Mount failed" : "Not mounted";
}

void StatusCard::build(lv_obj_t *page, const TapHandler &on_mount_or_stop)
{
    lv_obj_t *const card = ui_made(ui_create_card(page, "Card Status"));
    state_row_ = state_.build(card, LV_SYMBOL_SD_CARD, "Card", "Not mounted");
    size_ = add_value(card, LV_SYMBOL_DRIVE, "Size");
    free_ = add_value(card, LV_SYMBOL_SAVE, "Free");
    format_ = add_value(card, LV_SYMBOL_FILE, "Format");
    bus_speed_ = add_value(card, LV_SYMBOL_CHARGE, "Bus speed");
    button_ = add_button(card, LV_SYMBOL_SD_CARD, "Mount", "Mount card", on_mount_or_stop);
}

void StatusCard::show(const CardWork &work)
{
    show_state(work);
    show_details(work);
    show_button(work);
}

void StatusCard::show_state(const CardWork &work)
{
    if (!work.is_mounting()) return state_.show(text_of(work));
    const Progress progress = work.progress();
    std::array<char, 40> text;
    snprintf(text.data(), text.size(), "Mounting %s", speed_text(progress.next_speed_hz).data());
    state_.show(text.data(), progress.percent);
}

void StatusCard::show_details(const CardWork &work)
{
    const CardState &card = work.card();
    const CardDetails &details = work.details();
    if (card.bytes > 0) show_value(size_, size_text(card.bytes).data());
    else hide_row(size_);
    if (details.free_bytes) show_value(free_, size_text(*details.free_bytes).data());
    else hide_row(free_);
    if (card.is_mounted) show_value(format_, "SD Card");
    else hide_row(format_);
    if (details.bus_speed_hz) show_value(bus_speed_, speed_text(*details.bus_speed_hz).data());
    else hide_row(bus_speed_);
}

void StatusCard::show_button(const CardWork &work)
{
    if (work.is_mounting()) show_verb(button_, "Stop");
    else if (work.card().is_mounted || work.card().slot == SlotState::Empty) hide_row(button_);
    else show_verb(button_, "Mount card");
}

}   // namespace sd_card
