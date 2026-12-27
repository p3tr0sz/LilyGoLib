/**
 * @file      ui_watch_alarm.cpp
 * @license   MIT
 * @date      2026-12-26
 *
 * Alarm: the pages. services/clock/ keeps the alarms and says when they ring, also while the app is closed.
 */
#include "ui_define.h"
#include "ui_watch_clock_parts.h"

#if FACTORY_WATCH_UI && !defined(EXCLUDE_CLOCK_TOOLS)

#define ALARM_ROW_H             96
#define COLOR_DANGER            lv_color_hex(0xE5484D)

using namespace watch_clock;

static Alarms &alarms(void) { return clock_service().alarms; }

/* ── Pages: NULL while not open ── */

static struct {
    lv_obj_t *list;         /* Alarm list page: box the rows are rebuilt in */
    lv_obj_t *add_row;
    lv_obj_t *edit_time;    /* Edit page: the time value label */
    lv_obj_t *edit_repeat;  /* Edit page: the repeat value label */
    int edit_index;
    lv_obj_t *wheel[2];     /* Hour and minute on a time page */
    int wheel_target;       /* Alarm index, or -1 for a new alarm */
} alarm_ui = {NULL, NULL, NULL, NULL, -1, {NULL, NULL}, -1};

/* Repeat presets; any other set of days is shown by name. Bit 0 = Sunday. */
#define REPEAT_PRESETS  4
static const char *repeat_preset_names[REPEAT_PRESETS] = {"Once", "Every day", "Weekdays", "Weekends"};
static const uint8_t repeat_masks[REPEAT_PRESETS] = {0x00, 0x7F, 0x3E, 0x41};
/* Weeks start on Monday on the watch. */
static const uint8_t week_order[7] = {1, 2, 3, 4, 5, 6, 0};
static const char *day_long[7] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday",
                                  "Friday", "Saturday"};
static const char *day_short[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
static const char *day_tiny[7] = {"Su", "Mo", "Tu", "We", "Th", "Fr", "Sa"};

/* "Weekdays", or "Mon Wed Fri", or "Mo Tu We Th Sa" when there are more. */
static void repeat_name(char *out, size_t size, uint8_t days)
{
    for (uint8_t i = 0; i < REPEAT_PRESETS; ++i) {
        if (repeat_masks[i] == days) {
            lv_snprintf(out, size, "%s", repeat_preset_names[i]);
            return;
        }
    }
    int count = 0;
    for (int d = 0; d < 7; ++d) count += (days >> d) & 1;
    size_t len = 0;
    out[0] = 0;
    for (int i = 0; i < 7; ++i) {
        int d = week_order[i];
        if (!(days & (1 << d)) || len + 5 >= size) continue;
        len += (size_t)lv_snprintf(out + len, size - len, "%s%s", len ? " " : "",
                                   count > 3 ? day_tiny[d] : day_short[d]);
    }
}

static void toast_rings_in(size_t slot)
{
    const std::optional<uint32_t> seconds = alarms().rings_in_s(slot);
    if (!seconds) return;
    const uint32_t minutes = (*seconds + 59) / 60;
    char buf[40];
    if (minutes >= 60) {
        lv_snprintf(buf, sizeof(buf), "Rings in %" LV_PRIu32 " h %" LV_PRIu32 " min", minutes / 60, minutes % 60);
    } else {
        lv_snprintf(buf, sizeof(buf), "Rings in %" LV_PRIu32 " min", minutes);
    }
    ui_toast(buf);
}

/* ── Alarm pages ── */

static void alarm_list_refresh(void);

static void alarm_time_delete_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    alarm_ui.wheel[0] = alarm_ui.wheel[1] = NULL;
}

static int free_alarm_slot(void)
{
    for (size_t i = 0; i < Alarms::SLOTS; ++i) {
        if (!alarms().read(i)) return (int)i;
    }
    return -1;
}

static void alarm_time_set_cb(lv_event_t *e)
{
    if (!alarm_ui.wheel[0]) return;
    int index = alarm_ui.wheel_target;
    std::optional<Alarm> a;
    if (index < 0) {
        index = free_alarm_slot();
        if (index < 0) return;
        a = Alarm{};
    } else {
        a = alarms().read(index);
        if (!a) return;
    }
    a->hour = (uint8_t)lv_roller_get_selected(alarm_ui.wheel[0]);
    a->minute = (uint8_t)lv_roller_get_selected(alarm_ui.wheel[1]);
    a->is_on = true;    /* Picking a time means it should ring */
    alarms().write(index, *a);

    if (alarm_ui.edit_time) {
        lv_label_set_text_fmt(alarm_ui.edit_time, "%02d:%02d  " LV_SYMBOL_RIGHT, a->hour, a->minute);
    }
    alarm_list_refresh();
    toast_rings_in(index);
    ui_pop_page(lv_obj_get_parent(lv_obj_get_parent(lv_event_get_current_target_obj(e))));
}

static void open_alarm_time_page(lv_obj_t *from, int index)
{
    build_wheel_options();
    Alarm a;
    if (index >= 0) {
        a = alarms().read(index).value_or(a);
    } else {
        struct tm now;
        hw_get_date_time(now);
        a.hour = (uint8_t)now.tm_hour;
        a.minute = (uint8_t)now.tm_min;
    }
    alarm_ui.wheel_target = index;
    lv_obj_t *row;
    lv_obj_t *content = ui_push_wheel_page(from, index < 0 ? "New alarm" : "Alarm time", &row);
    lv_obj_add_event_cb(content, alarm_time_delete_cb, LV_EVENT_DELETE, NULL);
    alarm_ui.wheel[0] = ui_create_wheel(row, hour_options, a.hour, 130, true);
    wheel_colon(row);
    alarm_ui.wheel[1] = ui_create_wheel(row, minute_options, a.minute, 130, true);
    ui_create_card_icon_action(content, LV_SYMBOL_OK, alarm_time_set_cb);
}

static void alarm_add_cb(lv_event_t *e)
{
    if (free_alarm_slot() < 0) return;
    open_alarm_time_page(lv_event_get_current_target_obj(e), -1);
}

static void edit_switch_cb(lv_event_t *e)
{
    lv_obj_t *sw_obj = lv_event_get_target_obj(e);
    std::optional<Alarm> a = alarms().read(alarm_ui.edit_index);
    if (!a) return;
    a->is_on = lv_obj_has_state(sw_obj, LV_STATE_CHECKED);
    alarms().write(alarm_ui.edit_index, *a);
    alarm_list_refresh();
    toast_rings_in(alarm_ui.edit_index);
}

static uint8_t edited_days(void)
{
    const std::optional<Alarm> a = alarms().read(alarm_ui.edit_index);
    return a ? a->days : 0;
}

/* Repeat page: the presets as a radio list, then one switch per day. */
static struct {
    lv_obj_t *check[REPEAT_PRESETS];
    lv_obj_t *day_switch[7];    /* By tm wday */
} repeat_ui;

static void edit_repeat_label_update(uint8_t days)
{
    if (!alarm_ui.edit_repeat) return;
    char buf[40];
    repeat_name(buf, sizeof(buf) - 6, days);
    lv_strcat(buf, "  " LV_SYMBOL_RIGHT);
    lv_label_set_text(alarm_ui.edit_repeat, buf);
}

static void repeat_sync(uint8_t days)
{
    for (uint8_t i = 0; i < REPEAT_PRESETS; ++i) {
        if (repeat_ui.check[i]) lv_label_set_text(repeat_ui.check[i], repeat_masks[i] == days ? LV_SYMBOL_OK : "");
    }
    for (int d = 0; d < 7; ++d) {
        if (repeat_ui.day_switch[d]) lv_obj_set_state(repeat_ui.day_switch[d], LV_STATE_CHECKED, days & (1 << d));
    }
}

static void repeat_save(uint8_t days)
{
    std::optional<Alarm> a = alarms().read(alarm_ui.edit_index);
    if (!a) return;
    a->days = days & 0x7F;
    alarms().write(alarm_ui.edit_index, *a);
    repeat_sync(a->days);
    edit_repeat_label_update(a->days);
    alarm_list_refresh();
}

static void repeat_preset_cb(lv_event_t *e)
{
    uint32_t i = (uint32_t)(uintptr_t)lv_event_get_user_data(e);
    if (i < REPEAT_PRESETS) repeat_save(repeat_masks[i]);
}

static void repeat_day_cb(lv_event_t *e)
{
    lv_obj_t *sw_obj = lv_event_get_target_obj(e);
    int d = (int)(intptr_t)lv_obj_get_user_data(sw_obj);
    uint8_t days = edited_days();
    if (lv_obj_has_state(sw_obj, LV_STATE_CHECKED)) days |= (uint8_t)(1 << d);
    else days &= (uint8_t)~(1 << d);
    repeat_save(days);
}

static void repeat_page_delete_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    memset(&repeat_ui, 0, sizeof(repeat_ui));
}

static lv_obj_t *tappable_info_row(lv_obj_t *card, const char *icon, const char *title,
                                   const char *value, lv_event_cb_t cb, void *user_data)
{
    lv_obj_t *row = ui_create_card_info(card, icon, title, value);
    lv_obj_set_style_bg_color(row, UI_COLOR_CARD_FOCUS, LV_STATE_PRESSED);
    lv_obj_set_style_bg_opa(row, LV_OPA_COVER, LV_STATE_PRESSED);
    lv_obj_set_style_radius(row, 12, 0);
    lv_obj_add_event_cb(row, cb, LV_EVENT_CLICKED, user_data);
    return row;
}

static void edit_repeat_cb(lv_event_t *e)
{
    uint8_t days = edited_days();
    lv_obj_t *content = ui_push_page(lv_event_get_current_target_obj(e), "Repeat");
    lv_obj_add_event_cb(content, repeat_page_delete_cb, LV_EVENT_DELETE, NULL);

    lv_obj_t *card = ui_create_card(content, NULL);
    for (uint8_t i = 0; i < REPEAT_PRESETS; ++i) {
        lv_obj_t *row = tappable_info_row(card, NULL, repeat_preset_names[i], "",
                                          repeat_preset_cb, (void *)(uintptr_t)i);
        repeat_ui.check[i] = lv_obj_get_child(row, -1);
        lv_obj_add_style(repeat_ui.check[i], &ui_styles.accent_text, 0);
    }

    card = ui_create_card(content, "Days");
    for (int i = 0; i < 7; ++i) {
        int d = week_order[i];
        lv_obj_t *row = ui_create_card_switch(card, NULL, day_long[d], days & (1 << d), repeat_day_cb);
        repeat_ui.day_switch[d] = lv_obj_get_child(row, -1);
        lv_obj_set_user_data(repeat_ui.day_switch[d], (void *)(intptr_t)d);
    }
    repeat_sync(days);
}

static void edit_time_cb(lv_event_t *e)
{
    open_alarm_time_page(lv_event_get_current_target_obj(e), alarm_ui.edit_index);
}

static void edit_delete_cb(lv_event_t *e)
{
    alarms().remove(alarm_ui.edit_index);
    alarm_list_refresh();
    ui_toast("Alarm deleted");
    ui_pop_page(lv_obj_get_parent(lv_obj_get_parent(lv_event_get_current_target_obj(e))));
}

static void edit_page_delete_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    alarm_ui.edit_time = NULL;
    alarm_ui.edit_repeat = NULL;
}

static void open_alarm_edit_cb(lv_event_t *e)
{
    alarm_ui.edit_index = (int)(intptr_t)lv_event_get_user_data(e);
    const Alarm a = alarms().read(alarm_ui.edit_index).value_or(Alarm{});
    char title[12];
    lv_snprintf(title, sizeof(title), "%02d:%02d", a.hour, a.minute);
    lv_obj_t *content = ui_push_page(lv_event_get_current_target_obj(e), "Alarm");
    lv_obj_add_event_cb(content, edit_page_delete_cb, LV_EVENT_DELETE, NULL);

    lv_obj_t *card = ui_create_card(content, NULL);
    ui_create_card_switch(card, LV_SYMBOL_BELL, "Alarm", a.is_on, edit_switch_cb);
    lv_obj_t *row = ui_create_card_info(card, LV_SYMBOL_EDIT, "Time", title);
    lv_obj_set_style_bg_color(row, UI_COLOR_CARD_FOCUS, LV_STATE_PRESSED);
    lv_obj_set_style_bg_opa(row, LV_OPA_COVER, LV_STATE_PRESSED);
    lv_obj_set_style_radius(row, 12, 0);
    lv_obj_add_event_cb(row, edit_time_cb, LV_EVENT_CLICKED, NULL);
    alarm_ui.edit_time = lv_obj_get_child(row, -1);
    lv_obj_set_style_text_color(alarm_ui.edit_time, UI_COLOR_TEXT_SECONDARY, 0);
    lv_label_set_text_fmt(alarm_ui.edit_time, "%02d:%02d  " LV_SYMBOL_RIGHT, a.hour, a.minute);
    lv_obj_t *repeat_row = tappable_info_row(card, LV_SYMBOL_LOOP, "Repeat", "", edit_repeat_cb, NULL);
    alarm_ui.edit_repeat = lv_obj_get_child(repeat_row, -1);
    lv_obj_set_style_text_color(alarm_ui.edit_repeat, UI_COLOR_TEXT_SECONDARY, 0);
    lv_label_set_long_mode(alarm_ui.edit_repeat, LV_LABEL_LONG_DOT);
    edit_repeat_label_update(a.days);

    /* Directly in content: edit_delete_cb finds the page from the pill's row. */
    lv_obj_t *del_row = ui_create_card_icon_action(content, LV_SYMBOL_TRASH, edit_delete_cb);
    lv_obj_t *del = lv_obj_get_child(del_row, -1);
    lv_obj_set_style_bg_color(del, COLOR_DANGER, 0);
    lv_obj_set_style_bg_color(del, lv_color_darken(COLOR_DANGER, LV_OPA_30), LV_STATE_PRESSED);
    ui_require_hold(del);
}

/* "07:30   Weekdays    On" */
static void alarm_row_create(lv_obj_t *parent, size_t index, const Alarm &a)
{
    lv_obj_t *row = lv_obj_create(parent);
    lv_obj_add_style(row, &ui_styles.card, 0);
    lv_obj_set_size(row, LV_PCT(100), ALARM_ROW_H);
    lv_obj_set_style_radius(row, ALARM_ROW_H / 2, 0);
    lv_obj_set_style_pad_hor(row, 32, 0);
    lv_obj_set_style_pad_ver(row, 0, 0);
    lv_obj_set_style_pad_column(row, 16, 0);
    lv_obj_set_style_bg_color(row, UI_COLOR_CARD_FOCUS, LV_STATE_PRESSED);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(row, open_alarm_edit_cb, LV_EVENT_CLICKED, (void *)(intptr_t)index);

    lv_obj_t *time = lv_label_create(row);
    lv_label_set_text_fmt(time, "%02d:%02d", a.hour, a.minute);
    lv_obj_set_style_text_font(time, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(time, a.is_on ? UI_COLOR_TEXT_PRIMARY : UI_COLOR_TEXT_SECONDARY, 0);

    lv_obj_t *days = lv_label_create(row);
    char repeat[32];
    repeat_name(repeat, sizeof(repeat), a.days);
    lv_label_set_text(days, repeat);
    lv_obj_set_style_text_font(days, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(days, UI_COLOR_TEXT_SECONDARY, 0);
    lv_label_set_long_mode(days, LV_LABEL_LONG_DOT);
    lv_obj_set_flex_grow(days, 1);

    lv_obj_t *state = lv_label_create(row);
    lv_label_set_text(state, a.is_on ? "On" : "Off");
    lv_obj_set_style_text_font(state, &lv_font_montserrat_20, 0);
    if (a.is_on) lv_obj_add_style(state, &ui_styles.accent_text, 0);
    else lv_obj_set_style_text_color(state, UI_COLOR_TEXT_SECONDARY, 0);
}

static void alarm_list_refresh(void)
{
    if (!alarm_ui.list) return;
    lv_obj_clean(alarm_ui.list);
    int count = 0;
    for (size_t i = 0; i < Alarms::SLOTS; ++i) {
        const std::optional<Alarm> a = alarms().read(i);
        if (!a) continue;
        alarm_row_create(alarm_ui.list, i, *a);
        ++count;
    }
    if (count == 0) {
        lv_obj_t *empty = lv_label_create(alarm_ui.list);
        lv_label_set_text(empty, "No alarms");
        lv_obj_set_style_text_font(empty, &lv_font_montserrat_24, 0);
        lv_obj_set_style_text_color(empty, UI_COLOR_TEXT_SECONDARY, 0);
        lv_obj_set_style_pad_ver(empty, 48, 0);
    }
    if (count >= (int)Alarms::SLOTS) lv_obj_add_flag(alarm_ui.add_row, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_remove_flag(alarm_ui.add_row, LV_OBJ_FLAG_HIDDEN);
}

static void alarm_page_delete_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    alarm_ui.list = NULL;
    alarm_ui.add_row = NULL;
}

static void alarms_build(lv_obj_t *content)
{
    lv_obj_add_event_cb(content, alarm_page_delete_cb, LV_EVENT_DELETE, NULL);
    alarm_ui.list = plain_box(content, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(alarm_ui.list, 12, 0);
    alarm_ui.add_row = plain_box(content, LV_FLEX_FLOW_COLUMN);
    ui_create_card_icon_action(alarm_ui.add_row, LV_SYMBOL_PLUS, alarm_add_cb);
    alarm_list_refresh();
}

static void alarm_enter(lv_obj_t *parent) { clock_app_open(parent, alarms_build); }

app_t ui_alarm_main = {.setup_func_cb = alarm_enter, .exit_func_cb = clock_app_exit, .user_data = nullptr};

#endif /* FACTORY_WATCH_UI && !EXCLUDE_CLOCK_TOOLS */
