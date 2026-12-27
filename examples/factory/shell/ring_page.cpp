#include "ring_page.h"

#include "ui_kit/theme.h"

#include <cstdio>

namespace {

struct RingText {
    char text[16];
};

/* "07:30" of an alarm, "05:00" or "1:05:00" of the timer. */
RingText digits_of(const Ring &ring)
{
    RingText digits;
    const unsigned hours = ring.length_s / 3600, minutes = ring.length_s / 60 % 60, seconds = ring.length_s % 60;
    if (ring.kind == RingKind::Alarm) {
        snprintf(digits.text, sizeof(digits.text), "%02u:%02u", unsigned(ring.hour), unsigned(ring.minute));
    } else if (hours) {
        snprintf(digits.text, sizeof(digits.text), "%u:%02u:%02u", hours, minutes, seconds);
    } else {
        snprintf(digits.text, sizeof(digits.text), "%02u:%02u", minutes, seconds);
    }
    return digits;
}

RingText notice_id_of(size_t slot)
{
    RingText id;
    snprintf(id.text, sizeof(id.text), "alarm-%u", unsigned(slot));
    return id;
}

struct MissedText {
    char text[80];
};

/* "07:00 did not ring. It rings tomorrow at 07:00.", also "... did not ring on Saturday." */
MissedText missed_text_of(const MissedAlarm &missed)
{
    static constexpr const char *DAYS[] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
    char time[8], again[32] = "";
    snprintf(time, sizeof(time), "%02u:%02u", missed.hour % 24u, missed.minute % 60u);
    if (missed.rings_again != RingsAgain::No) {
        snprintf(again, sizeof(again), " It rings %s at %s.",
                 missed.rings_again == RingsAgain::Today ? "today" : "tomorrow", time);
    }
    const bool is_older = missed.days_ago > 1;
    const char *day = is_older ? DAYS[missed.weekday % 7] : missed.days_ago == 1 ? "yesterday" : "";
    MissedText text;
    snprintf(text.text, sizeof(text.text), "%s did not ring%s%s.%s", time, is_older ? " on " : *day ? " " : "", day, again);
    return text;
}

lv_obj_t *add_label(lv_obj_t *parent, const char *text, const lv_font_t *font, lv_color_t color)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, color, 0);
    return label;
}

lv_obj_t *add_column(lv_obj_t *parent, int32_t gap)
{
    lv_obj_t *column = lv_obj_create(parent);
    lv_obj_remove_style_all(column);
    lv_obj_set_flex_flow(column, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(column, gap, 0);
    lv_obj_remove_flag(column, LV_OBJ_FLAG_SCROLLABLE);
    return column;
}

/* Grey, for the button that is not the main one. */
void make_secondary(lv_obj_t *button)
{
    lv_obj_set_style_bg_color(button, UI_COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_color(button, UI_COLOR_CARD_FOCUS, LV_STATE_PRESSED);
    lv_obj_set_style_text_color(button, UI_COLOR_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_color(button, UI_COLOR_TEXT_PRIMARY, LV_STATE_PRESSED);
}

}   // namespace

void RingPage::poll()
{
    const std::optional<Ring> ring = parts_.ringing.tick();
    if (ring && !page_) open(*ring);
    if (!ring) {
        close();
        tell_unanswered();
        take_untrue_notice_back();
        tell_missed();
    }
}

void RingPage::open(const Ring &ring)
{
    page_ = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(page_);
    lv_obj_set_size(page_, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(page_, UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(page_, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_hor(page_, parts_.side_margin, 0);
    lv_obj_set_style_pad_top(page_, 28, 0);
    lv_obj_set_style_pad_bottom(page_, 24, 0);
    lv_obj_set_flex_flow(page_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(page_, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_add_flag(page_, LV_OBJ_FLAG_CLICKABLE);      /* taps do not reach the app below */
    lv_obj_remove_flag(page_, LV_OBJ_FLAG_SCROLLABLE);
    add_head(ring);
    add_digits(ring);
    add_buttons(ring);
    lv_obj_update_layout(page_);            /* it covers what is below from now on, not from the next frame */
    alert_timer_ = lv_timer_create(alert_cb, VIBRATE_EVERY_MS, this);
    parts_.wake_display();                  /* now that there is something to see, and before the alert, which needs it */
    alert();
}

void RingPage::close()
{
    if (!page_) return;
    lv_timer_delete(alert_timer_);
    lv_obj_delete(page_);
    alert_timer_ = nullptr;
    page_ = nullptr;
}

void RingPage::add_head(const Ring &ring)
{
    lv_obj_t *head = add_column(page_, 6);
    lv_obj_set_size(head, LV_PCT(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_align(head, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    add_label(head, LV_SYMBOL_BELL, parts_.bell_font, UI_COLOR_ACCENT);
    add_label(head, ring.kind == RingKind::Alarm ? "Alarm" : "Timer done", parts_.title_font, UI_COLOR_TEXT_SECONDARY);
}

void RingPage::add_digits(const Ring &ring)
{
    add_label(page_, digits_of(ring).text, parts_.digits_font, UI_COLOR_TEXT_PRIMARY);
}

void RingPage::add_buttons(const Ring &ring)
{
    lv_obj_t *box = add_column(page_, 4);
    lv_obj_set_size(box, LV_PCT(100), LV_SIZE_CONTENT);
    if (ring.kind == RingKind::Alarm) {
        static_assert(Ringing::SNOOZE_MIN == 9, "the texts below say so");
        lv_obj_t *snooze = lv_obj_get_child(parts_.create_pill(box, nullptr, "Snooze 9 min", nullptr), -1);
        make_secondary(snooze);
        lv_obj_add_event_cb(snooze, snooze_cb, LV_EVENT_CLICKED, this);
    }
    lv_obj_t *stop = lv_obj_get_child(parts_.create_pill(box, nullptr, "Stop", nullptr), -1);
    lv_obj_add_event_cb(stop, stop_cb, LV_EVENT_CLICKED, this);
}

void RingPage::alert()
{
    parts_.haptics.play(Haptic::Alert);
    lv_display_trigger_activity(nullptr);       /* the display stays lit */
}

void RingPage::tell_unanswered()
{
    const std::optional<Ring> ring = parts_.ringing.unanswered();
    if (!ring) return;
    char text[48];
    snprintf(text, sizeof(text), "%s rang for a minute.", digits_of(*ring).text);
    if (parts_.notify("", ring->kind == RingKind::Alarm ? "Missed alarm" : "Missed timer", text)) {
        parts_.ringing.unanswered_was_told();
    }
}

void RingPage::take_untrue_notice_back()
{
    const std::optional<size_t> slot = parts_.ringing.untrue_notice();
    if (!slot) return;
    parts_.take_notice_back(notice_id_of(*slot).text);
    parts_.ringing.untrue_notice_was_taken_back();
}

void RingPage::tell_missed()
{
    const std::optional<MissedAlarm> missed = parts_.ringing.missed();
    if (missed && parts_.notify(notice_id_of(missed->slot).text, "Missed alarm", missed_text_of(*missed).text)) {
        parts_.ringing.missed_was_told();
    }
}

void RingPage::alert_cb(lv_timer_t *timer)
{
    static_cast<RingPage *>(lv_timer_get_user_data(timer))->alert();
}

void RingPage::stop_cb(lv_event_t *event)
{
    RingPage &self = *static_cast<RingPage *>(lv_event_get_user_data(event));
    self.parts_.ringing.stop();
    self.close();
}

void RingPage::snooze_cb(lv_event_t *event)
{
    RingPage &self = *static_cast<RingPage *>(lv_event_get_user_data(event));
    const bool is_snoozed = self.parts_.ringing.snooze();
    self.close();
    if (is_snoozed) self.parts_.toast("Snoozed for 9 min");
}
