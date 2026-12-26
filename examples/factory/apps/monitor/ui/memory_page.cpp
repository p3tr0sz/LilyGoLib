/**
 * @file  memory_page.cpp
 * @brief The Monitor's memory page on the watch (memory_page.h).
 */
#include "memory_page.h"

/* Laid out for the screen of this board. */
#if defined(ARDUINO_T_WATCH_S3_ULTRA)

#include "apps/monitor/application/memory_page_data.h"
#include "apps/monitor/application/memory_words.h"
#include "ui_kit/cards.h"
#include "ui_kit/fonts.h"
#include "ui_kit/labels.h"
#include "ui_kit/made.h"
#include "ui_kit/theme.h"

static constexpr uint32_t kRefreshMs = 5000;

namespace {

lv_obj_t *paragraph(lv_obj_t *card, const char *text)
{
    lv_obj_t *label = ui_made(ui_create_note(card, text));
    lv_obj_set_style_pad_bottom(label, 8, 0);
    return label;
}

/* For what a person looks for first, not an explanation. */
lv_obj_t *statement(lv_obj_t *card)
{
    lv_obj_t *label = paragraph(card, "");
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT_PRIMARY, 0);
    return label;
}

/* Hidden while there is nothing to say. */
void say(lv_obj_t *label, const char *text)
{
    ui_label_set_text_if_changed(label, text);
    if (text[0]) lv_obj_remove_flag(label, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(label, LV_OBJ_FLAG_HIDDEN);
}

lv_obj_t *box(lv_obj_t *parent, int32_t width, lv_flex_flow_t flow)
{
    lv_obj_t *box = ui_made(lv_obj_create(parent));
    lv_obj_remove_style_all(box);
    lv_obj_set_size(box, width, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(box, flow);
    lv_obj_remove_flag(box, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE));
    return box;
}

/* A big number over its name, which has the mark it has in the graph. Returns the number. */
lv_obj_t *headline(lv_obj_t *parent, const char *name, lv_color_t color, int32_t mark_height)
{
    lv_obj_t *column = box(parent, LV_PCT(50), LV_FLEX_FLOW_COLUMN);
    lv_obj_t *number = ui_made(lv_label_create(column));
    lv_label_set_text(number, "");
    lv_obj_set_style_text_font(number, ui_number_font(), 0);
    lv_obj_set_style_text_color(number, UI_COLOR_TEXT_PRIMARY, 0);

    lv_obj_t *key = box(column, LV_SIZE_CONTENT, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(key, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(key, 8, 0);
    lv_obj_t *mark = box(key, 18, LV_FLEX_FLOW_ROW);
    lv_obj_set_height(mark, mark_height);
    lv_obj_set_style_bg_color(mark, color, 0);
    lv_obj_set_style_bg_opa(mark, LV_OPA_COVER, 0);
    ui_made(ui_create_caption(key, name));
    return number;
}

/* Lies over the lower end of the view wherever the page is scrolled to, and moves nothing. Made with its text, because
 * it is needed when there is no memory. Hidden at first. */
lv_obj_t *busy_message(lv_obj_t *content)
{
    lv_obj_t *message = ui_made(lv_label_create(content));
    lv_obj_add_flag(message, (lv_obj_flag_t)(LV_OBJ_FLAG_FLOATING | LV_OBJ_FLAG_HIDDEN));
    lv_label_set_text(message, memory_words::kBusy);
    lv_label_set_long_mode(message, LV_LABEL_LONG_WRAP);
    lv_obj_set_width(message, LV_PCT(90));
    lv_obj_set_style_text_font(message, ui_caption_font(), 0);
    lv_obj_set_style_text_color(message, UI_COLOR_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_align(message, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_bg_color(message, UI_COLOR_CARD_FOCUS, 0);
    lv_obj_set_style_bg_opa(message, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(message, 28, 0);
    lv_obj_set_style_pad_hor(message, 28, 0);
    lv_obj_set_style_pad_ver(message, 14, 0);
    lv_obj_align(message, LV_ALIGN_BOTTOM_MID, 0, -24);
    return message;
}

}  // namespace

void MemoryPage::build(lv_obj_t *content, const MemoryPageData &data)
{
    build_graph_card(content);
    lv_obj_t *card = ui_made(ui_create_card(content, memory_words::kFailures));
    no_failures_ = statement(card);
    about_failures_ = paragraph(card, "");
    not_recorded_ = statement(card);
    failures_.start(card);
    card = ui_made(ui_create_card(content, memory_words::kApps));
    no_apps_ = statement(card);
    about_apps_ = paragraph(card, "");
    apps_.start(card);
    busy_ = busy_message(content);
    show(data);
    refresh_ = ui_start_timer(refresh_cb, kRefreshMs, this);
}

void MemoryPage::build_graph_card(lv_obj_t *content)
{
    lv_obj_t *card = ui_made(ui_create_card(content, nullptr));
    lv_obj_t *numbers = box(card, LV_PCT(100), LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_bottom(numbers, 12, 0);
    free_ = headline(numbers, memory_words::kFree, UI_COLOR_TEXT_PRIMARY, 3);
    largest_ = headline(numbers, memory_words::kLargest, UI_COLOR_ACCENT, 14);
    graph_.build(card);
    lv_obj_set_style_pad_top(paragraph(card, memory_words::kBluetooth), 8, 0);
    lowest_ = paragraph(card, "");
    paragraph(card, memory_words::kGraphHelp);
}

void MemoryPage::refresh_cb(lv_timer_t *timer)
{
    static_cast<MemoryPage *>(lv_timer_get_user_data(timer))->refresh();
}

/* From a timer of LVGL, which knows no exceptions. */
void MemoryPage::refresh()
{
    try {
        MemoryPageData data;
        if (read_memory_page(data)) {
            show(data);
            return;
        }
    } catch (const std::bad_alloc &) {
        /* Another task was faster. */
    }
    lv_obj_remove_flag(busy_, LV_OBJ_FLAG_HIDDEN);
}

void MemoryPage::show(const MemoryPageData &data)
{
    lv_obj_add_flag(busy_, LV_OBJ_FLAG_HIDDEN);
    ui_label_set_text_if_changed(free_, memory_words::amount((uint32_t)data.now.free).c_str());
    ui_label_set_text_if_changed(largest_, memory_words::amount((uint32_t)data.now.largest).c_str());
    graph_.show(data.graph);
    say(lowest_, memory_words::lowest(data.graph).c_str());
    show_failures(data);
    show_apps(data);
}

void MemoryPage::show_failures(const MemoryPageData &data)
{
    const bool none = data.failures.empty() && data.dropped == 0;
    say(no_failures_, none ? memory_words::kNoFailures : "");
    say(about_failures_, none ? "" : memory_words::kFailuresHelp);
    say(not_recorded_, memory_words::not_recorded(data.dropped).c_str());
    for (size_t i = 0; i < data.failures.size(); i++) {
        failures_.show(i, { memory_words::failure_title(data.failures[i]),
                            memory_words::failure_detail(data.failures[i], data.uptime_s), "" });
    }
}

void MemoryPage::show_apps(const MemoryPageData &data)
{
    say(no_apps_, data.apps.empty() ? memory_words::kNoApps : "");
    say(about_apps_, data.apps.empty() ? "" : memory_words::kAppsHelp);
    for (size_t i = 0; i < data.apps.size(); i++) {
        const AppRamRow &app = data.apps[i];
        apps_.show(i, { app.app, memory_words::app_detail(app), memory_words::app_change(app) });
    }
}

/* From a tap, where no exception may leave. */
void MemoryPage::open(lv_obj_t *from)
{
    MemoryPageData data;
    bool is_read = false;
    try {
        is_read = read_memory_page(data);
    } catch (const std::bad_alloc &) {
        /* Another task was faster. */
    }
    if (!is_read) return ui_say_no_memory();
    page_.open(from, "Memory", [&](lv_obj_t *content) { build(content, data); }, kMemoryPageRoom);
}

#endif /* ARDUINO_T_WATCH_S3_ULTRA */
