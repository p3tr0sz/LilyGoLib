/**
 * @file      ui_nfc_emulation.cpp
 * @author    Lewis He (lewishe@outlook.com)
 * @license   MIT
 * @copyright Copyright (c) 2026  ShenZhen XinYuan Electronic Technology Co., Ltd
 * @date      2026-08-11
 *
 */
#include <LilyGoLog.h>
#include "ui_define.h"
#include "lifecycle/resources/nfc_resource.h"

#if defined(ARDUINO) && !defined(EXCLUDE_NFC_EMULATION)

#include <SD.h>
#include <string.h>
#include <ctype.h>
#include "capture_store.h"
#include "psram_static.h"

#define NFC_CATALOG "nfc"
#define MAX_CAPTURES 24

static lv_obj_t *page_container = NULL;
static lv_obj_t *state_value = NULL;
static lv_obj_t *template_value = NULL;
static lv_obj_t *tech_value = NULL;
static lv_obj_t *count_value = NULL;
static lv_obj_t *payload_value = NULL;
static lv_obj_t *hint_value = NULL;
static lv_obj_t *tech_dropdown = NULL;
static lv_obj_t *url_btn = NULL;
static lv_obj_t *text_btn = NULL;
static lv_obj_t *wifi_btn = NULL;
#if FACTORY_WATCH_UI
/* Watch: one scrolling list of cards. Pills and rows are shown or hidden by
 * update_controls(); the buttons above stay NULL on the watch. */
static lv_obj_t *url_row = NULL;
static lv_obj_t *text_row = NULL;
static lv_obj_t *wifi_row = NULL;
static lv_obj_t *stop_row = NULL;
static lv_obj_t *tech_row = NULL;
static lv_obj_t *sharing_row = NULL;
static lv_obj_t *reads_row = NULL;
static lv_obj_t *content_card = NULL;
static bool watch_has_shared = false;
#endif

static bool nfc_card_running = false;
static LilyGoNfcEmulationKind active_kind = LILYGO_NFC_EMULATION_URL;
static LilyGoNfcEmulationTech selected_tech = LILYGO_NFC_EMULATION_TECH_NFCF_T3T;

static const char *kDefaultUrl = "https://github.com/Xinyuan-LilyGO";
static const char *kDefaultText = "LilyGo NFC Card Emulation";
static const char *kDefaultWifiSsid = "LilyGo-NFC";
static const char *kDefaultWifiPassword = "12345678";

/* NDEF replay: re-emit a tag the NFC Reader captured (saved to /nfc/_last.replay).
 * The emulation config holds const char* pointers, so the parsed payload must live
 * in these static buffers for as long as the emulation session runs. */
static lv_obj_t *replay_btn = NULL;
static lv_obj_t *capture_dropdown = NULL;   /* pick which saved capture to replay */
#if FACTORY_WATCH_UI
static lv_obj_t *replay_row = NULL;
#endif
static char replay_url[256];
static char replay_text[256];
static char replay_ssid[64];
static char replay_pass[64];
static uint8_t replay_uid[10];              /* captured UID for UID replay (NFC-A) */
static uint8_t replay_uid_len = 0;
static LilyGoNfcEmulationKind replay_kind = LILYGO_NFC_EMULATION_URL;

/* In PSRAM (psram_static.h): ~1.5 KB of capture file base names, read/written only on the UI
 * thread (the emulation app's LVGL callbacks); never DMA'd or touched by the NFC front-end. */
static char (&capture_names)[MAX_CAPTURES][64] = psram_array<char[64], MAX_CAPTURES>();   /* base names of /nfc/*.txt */
static int capture_count_n = 0;

/* The watch's plain words, or the original text on other boards. */
static const char *pick_text(const char *watch, const char *other)
{
#if FACTORY_WATCH_UI
    (void)other;
    return watch;
#else
    (void)watch;
    return other;
#endif
}

static bool compact_screen()
{
    return lv_display_get_horizontal_resolution(NULL) <= 320 ||
           lv_display_get_vertical_resolution(NULL) <= 240;
}

static bool short_wide_screen()
{
    return lv_display_get_vertical_resolution(NULL) <= 240;
}

static bool round_safe_screen()
{
#if defined(ARDUINO_T_WATCH_S3_ULTRA)
    return true;
#else
    return lv_display_get_horizontal_resolution(NULL) >= 480 &&
           lv_display_get_vertical_resolution(NULL) >= 360;
#endif
}

static int32_t panel_gap()
{
    return short_wide_screen() ? 4 : 8;
}

static void apply_round_safe_area(lv_obj_t *content)
{
    if (!content || !round_safe_screen()) return;

    lv_obj_t *root = (lv_obj_t *)lv_obj_get_user_data(content);
    if (!root || lv_obj_get_child_count(root) < 2) return;

    lv_obj_t *nav = lv_obj_get_child(root, 0);
    lv_obj_t *divider = lv_obj_get_child(root, 1);
    if (nav) {
        lv_obj_set_height(nav, 44);
        lv_obj_align(nav, LV_ALIGN_TOP_MID, 0, 8);

        if (lv_obj_get_child_count(nav) > 0) {
            lv_obj_t *back_btn = lv_obj_get_child(nav, 0);
            lv_obj_align(back_btn, LV_ALIGN_LEFT_MID, 22, 0);
        }
    }
    if (divider && nav) {
        lv_obj_align_to(divider, nav, LV_ALIGN_OUT_BOTTOM_MID, 0, 0);
    }

    const int32_t content_y = 53;
    const int32_t bottom_bar_h = 44;
    int32_t content_h = lv_display_get_vertical_resolution(NULL) - content_y - bottom_bar_h;
    if (content_h < 120) content_h = 120;
    lv_obj_set_height(content, content_h);
    lv_obj_align(content, LV_ALIGN_TOP_MID, 0, content_y);
}

static void add_to_group(lv_obj_t *obj)
{
    if (!obj) return;
    lv_group_t *group = lv_group_get_default();
    if (group && lv_obj_get_group(obj) != group) {
        lv_group_add_obj(group, obj);
    }
    lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
}

static lv_obj_t *create_panel(lv_obj_t *parent, int32_t height)
{
    lv_obj_t *panel = lv_obj_create(parent);
    lv_obj_set_width(panel, LV_PCT(100));
    if (height > 0) {
        lv_obj_set_height(panel, height);
    } else {
        lv_obj_set_height(panel, 1);
        lv_obj_set_flex_grow(panel, 1);
    }
    lv_obj_set_style_bg_color(panel, UI_COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(panel, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(panel, 1, 0);
    lv_obj_set_style_border_color(panel, UI_COLOR_DIVIDER, 0);
    lv_obj_set_style_radius(panel, 8, 0);
    lv_obj_set_style_pad_all(panel, compact_screen() ? 5 : 10, 0);
    lv_obj_remove_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
    return panel;
}

static lv_obj_t *create_plain_container(lv_obj_t *parent, lv_flex_flow_t flow)
{
    lv_obj_t *obj = lv_obj_create(parent);
    lv_obj_set_width(obj, LV_PCT(100));
    lv_obj_set_height(obj, 1);
    lv_obj_set_flex_grow(obj, 1);
    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_shadow_width(obj, 0, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_set_style_pad_row(obj, panel_gap(), 0);
    lv_obj_set_style_pad_column(obj, panel_gap(), 0);
    lv_obj_set_flex_flow(obj, flow);
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    return obj;
}

static lv_obj_t *create_metric(lv_obj_t *parent, const char *title, const char *value)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_set_height(box, LV_PCT(100));
    lv_obj_set_width(box, 1);
    lv_obj_set_flex_grow(box, 1);
    lv_obj_set_style_bg_opa(box, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(box, 0, 0);
    lv_obj_set_style_pad_all(box, 0, 0);
    lv_obj_set_style_pad_row(box, 1, 0);
    lv_obj_set_flex_flow(box, LV_FLEX_FLOW_COLUMN);
    lv_obj_remove_flag(box, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_t *title_label = lv_label_create(box);
    lv_label_set_text(title_label, title);
    lv_obj_set_width(title_label, LV_PCT(100));
    lv_obj_set_style_text_color(title_label, UI_COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(title_label, &lv_font_montserrat_12, 0);
    lv_label_set_long_mode(title_label, LV_LABEL_LONG_DOT);

    lv_obj_t *value_label = lv_label_create(box);
    lv_label_set_text(value_label, value ? value : "--");
    lv_obj_set_width(value_label, LV_PCT(100));
    lv_obj_set_style_text_color(value_label, UI_COLOR_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_font(value_label, &lv_font_montserrat_12, 0);
    lv_label_set_long_mode(value_label, LV_LABEL_LONG_DOT);
    return value_label;
}

static lv_obj_t *button_label(lv_obj_t *btn)
{
    if (!btn || lv_obj_get_child_count(btn) == 0) return NULL;
    return lv_obj_get_child(btn, 0);
}

static void set_button_text(lv_obj_t *btn, const char *text)
{
    lv_obj_t *label = button_label(btn);
    if (label) {
        lv_label_set_text(label, text ? text : "");
        lv_obj_center(label);
    }
}

static lv_obj_t *create_template_button(lv_obj_t *parent, const char *text, lv_event_cb_t cb)
{
    lv_obj_t *btn = lv_btn_create(parent);
    lv_obj_set_height(btn, 30);
    lv_obj_set_width(btn, 1);
    lv_obj_set_flex_grow(btn, 1);
    lv_obj_set_style_radius(btn, 8, 0);
    lv_obj_set_style_border_width(btn, 0, 0);
    lv_obj_set_style_pad_all(btn, 0, 0);
    lv_obj_set_style_bg_color(btn, UI_COLOR_ACCENT, 0);
    lv_obj_set_style_bg_color(btn, UI_COLOR_WARNING, LV_STATE_CHECKED);
    lv_obj_set_style_bg_color(btn, UI_COLOR_ACCENT_DIM, LV_STATE_CHECKED | LV_STATE_PRESSED);
    lv_obj_set_style_bg_color(btn, UI_COLOR_TRACK, LV_STATE_DISABLED);
    lv_obj_set_style_text_color(btn, UI_COLOR_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_color(btn, UI_COLOR_TEXT_PRIMARY, LV_STATE_CHECKED);
    lv_obj_set_style_text_color(btn, UI_COLOR_TEXT_SECONDARY, LV_STATE_DISABLED);
    ui_add_accent_focus_style(btn);
    lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);
    add_to_group(btn);

    lv_obj_t *label = lv_label_create(btn);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_12, 0);
    lv_obj_center(label);
    return btn;
}

static void set_label_text(lv_obj_t *label, const char *text)
{
    if (label) {
        lv_label_set_text(label, text ? text : "--");
    }
}

static const char *template_short_name(LilyGoNfcEmulationKind kind)
{
    switch (kind) {
    case LILYGO_NFC_EMULATION_URL:
        return pick_text("Link", "URL");
    case LILYGO_NFC_EMULATION_TEXT:
        return "Text";
    case LILYGO_NFC_EMULATION_WIFI:
        return pick_text("Wi-Fi", "WiFi");
    case LILYGO_NFC_EMULATION_UID:
        return pick_text("Card ID", "UID");
    default:
        return "--";
    }
}

/* Parse up to 10 hex UID bytes from "04 A1 B2" / "04:a1:b2" / "04A1B2" into out.
 * Returns the byte count (0 on none); NFC-A UIDs are 4, 7 or 10 bytes. */
static uint8_t parse_uid_hex(const char *s, uint8_t *out, uint8_t max)
{
    uint8_t n = 0;
    while (*s && n < max) {
        while (*s && !isxdigit((unsigned char)*s)) s++;
        if (!*s) break;
        char h = *s++;
        if (!isxdigit((unsigned char)*s)) break;   /* need a full byte */
        char l = *s++;
        auto nib = [](char c) -> int {
            if (c >= '0' && c <= '9') return c - '0';
            if (c >= 'a' && c <= 'f') return c - 'a' + 10;
            return c - 'A' + 10;
        };
        out[n++] = (uint8_t)((nib(h) << 4) | nib(l));
    }
    return n;
}

static const char *event_state_text(LilyGoNfcEvent event, const LilyGoNfcEmulationStatus &status)
{
    if (event == LILYGO_NFC_EVENT_START_FAILED ||
            event == LILYGO_NFC_EVENT_EMULATION_ERROR) {
        return pick_text("Couldn't share", "Error");
    }
    if (event == LILYGO_NFC_EVENT_STOPPED) {
        return "Stopped";
    }
    if (event == LILYGO_NFC_EVENT_EMULATION_ACTIVATED) {
        return pick_text("Phone connected", "Reading");
    }
    if (status.readerActive) {
        return pick_text("Phone connected", "Reading");
    }
    if (nfc_card_running || event == LILYGO_NFC_EVENT_EMULATION_RELEASED ||
            event == LILYGO_NFC_EVENT_EMULATION_STARTED) {
        return pick_text("Waiting for phone", "Waiting");
    }
    return pick_text("Ready", "Idle");
}

static void update_controls()
{
    const bool url_active = nfc_card_running && active_kind == LILYGO_NFC_EMULATION_URL;
    const bool text_active = nfc_card_running && active_kind == LILYGO_NFC_EMULATION_TEXT;
    const bool wifi_active = nfc_card_running && active_kind == LILYGO_NFC_EMULATION_WIFI;

    if (tech_dropdown) {
        if (nfc_card_running) {
            lv_obj_add_state(tech_dropdown, LV_STATE_DISABLED);
        } else {
            lv_obj_clear_state(tech_dropdown, LV_STATE_DISABLED);
            lv_dropdown_set_selected(tech_dropdown, selected_tech);
        }
    }

    if (url_btn) {
        set_button_text(url_btn, url_active ? "Stop" : "URL");
        if (nfc_card_running && !url_active) lv_obj_add_state(url_btn, LV_STATE_DISABLED);
        else lv_obj_clear_state(url_btn, LV_STATE_DISABLED);
        if (url_active) lv_obj_add_state(url_btn, LV_STATE_CHECKED);
        else lv_obj_clear_state(url_btn, LV_STATE_CHECKED);
    }
    if (text_btn) {
        set_button_text(text_btn, text_active ? "Stop" : "Text");
        if (nfc_card_running && !text_active) lv_obj_add_state(text_btn, LV_STATE_DISABLED);
        else lv_obj_clear_state(text_btn, LV_STATE_DISABLED);
        if (text_active) lv_obj_add_state(text_btn, LV_STATE_CHECKED);
        else lv_obj_clear_state(text_btn, LV_STATE_CHECKED);
    }
    if (wifi_btn) {
        set_button_text(wifi_btn, wifi_active ? "Stop" : "WiFi");
        if (nfc_card_running && !wifi_active) lv_obj_add_state(wifi_btn, LV_STATE_DISABLED);
        else lv_obj_clear_state(wifi_btn, LV_STATE_DISABLED);
        if (wifi_active) lv_obj_add_state(wifi_btn, LV_STATE_CHECKED);
        else lv_obj_clear_state(wifi_btn, LV_STATE_CHECKED);
    }
    if (replay_btn) {
        /* No "active" kind of its own; the matching template button shows Stop. */
        if (nfc_card_running) lv_obj_add_state(replay_btn, LV_STATE_DISABLED);
        else lv_obj_clear_state(replay_btn, LV_STATE_DISABLED);
    }

#if FACTORY_WATCH_UI
    /* Share/Replay pills while idle, one "Stop" pill while sharing. */
    ui_card_row_set_hidden(url_row, nfc_card_running);
    ui_card_row_set_hidden(text_row, nfc_card_running);
    ui_card_row_set_hidden(wifi_row, nfc_card_running);
    ui_card_row_set_hidden(replay_row, nfc_card_running);
    ui_card_row_set_hidden(stop_row, !nfc_card_running);
    /* The type can't change while sharing; what's shared shows once started. */
    ui_card_row_set_hidden(tech_row, nfc_card_running);
    ui_card_row_set_hidden(sharing_row, !watch_has_shared);
    ui_card_row_set_hidden(reads_row, !watch_has_shared);
    if (content_card) {
        if (watch_has_shared) lv_obj_remove_flag(content_card, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(content_card, LV_OBJ_FLAG_HIDDEN);
    }
#endif
}

static void format_count_label(const LilyGoNfcEmulationStatus &status)
{
    char buf[32];
#if FACTORY_WATCH_UI
    snprintf(buf, sizeof(buf), "%lu", static_cast<unsigned long>(status.readCount));
#else
    snprintf(buf, sizeof(buf), "R%lu F%lu",
             static_cast<unsigned long>(status.readCount),
             static_cast<unsigned long>(status.exchangeCount));
#endif
    set_label_text(count_value, buf);
}

static void update_emulation_view(LilyGoNfcEvent event, const LilyGoNfcEmulationStatus &status)
{
    if (!page_container) return;

    char buf[192];
    set_label_text(state_value, event_state_text(event, status));
#if FACTORY_WATCH_UI
    set_label_text(template_value, template_short_name(status.kind));
#else
    set_label_text(template_value, status.templateName[0] ? status.templateName : template_short_name(status.kind));
#endif

    if (status.readerActive && status.activeTechnology[0] && strcmp(status.activeTechnology, "--") != 0) {
        snprintf(buf, sizeof(buf), "%s/%s", status.activeTechnology, status.activeInterface);
    } else {
        snprintf(buf, sizeof(buf), "%s%s",
                 lilygoNfcEmulationTechName(status.tech),
                 status.experimental ? " Exp" : "");
    }
    set_label_text(tech_value, buf);

    format_count_label(status);
    set_label_text(payload_value, status.payloadPreview[0] ? status.payloadPreview : "--");

    if (event == LILYGO_NFC_EVENT_START_FAILED ||
            event == LILYGO_NFC_EVENT_EMULATION_ERROR) {
#if FACTORY_WATCH_UI
        snprintf(buf, sizeof(buf), "%s", status.errorText[0] ? status.errorText : "Try again");
#else
        snprintf(buf, sizeof(buf), "Error %u: %s",
                 status.lastError,
                 status.errorText[0] ? status.errorText : "NFC emulation error");
#endif
        set_label_text(hint_value, buf);
    } else if (event == LILYGO_NFC_EVENT_EMULATION_ACTIVATED) {
        set_label_text(hint_value, pick_text("Keep the phone close", "Phone detected. Keep it close."));
    } else if (event == LILYGO_NFC_EVENT_EMULATION_RELEASED) {
        set_label_text(hint_value, pick_text("Done. Waiting for next phone", "Read finished. Waiting for next phone."));
    } else if (event == LILYGO_NFC_EVENT_STOPPED) {
        set_label_text(hint_value, pick_text("Pick what to share", "Stopped."));
    } else if (status.tech == LILYGO_NFC_EMULATION_TECH_NFCA_T4T) {
        set_label_text(hint_value, pick_text("Type A may not work", "NFC-A T4T is experimental."));
    } else {
        set_label_text(hint_value, pick_text("Hold a phone to the watch", "Hold phone near NFC antenna."));
    }

    update_controls();
}

static void nfc_emulation_event_callback(LilyGoNfcEvent event,
        const LilyGoNfcEmulationStatus &status,
        void *userData)
{
    (void)userData;
    LILYGO_LOG_PRINTF("NFC card event: %s  state:%s  kind:%s  tech:%s  reads:%lu  exchanges:%lu  err:%u\n",
                  lilygoNfcEventName(event),
                  lilygoNfcStateName(status.state),
                  lilygoNfcEmulationKindName(status.kind),
                  lilygoNfcEmulationTechName(status.tech),
                  static_cast<unsigned long>(status.readCount),
                  static_cast<unsigned long>(status.exchangeCount),
                  status.lastError);

    if (event == LILYGO_NFC_EVENT_EMULATION_STARTED) {
        nfc_card_running = true;
    } else if (event == LILYGO_NFC_EVENT_STOPPED ||
               event == LILYGO_NFC_EVENT_START_FAILED ||
               !LilyGoNfc.isRunning()) {
        nfc_card_running = false;
    }

    if (event == LILYGO_NFC_EVENT_EMULATION_ACTIVATED) {
        hw_feedback();
    }
    update_emulation_view(event, status);
}

static bool start_template(LilyGoNfcEmulationKind kind)
{
    if (nfc_card_running) {
        if (kind == active_kind) {
            nfc_card_running = false;
            hw_stop_nfc();
            update_controls();
            set_label_text(state_value, "Stopped");
            set_label_text(hint_value, pick_text("Pick what to share", "Stopped."));
        }
        return false;
    }

    LilyGoNfcEmulationConfig config = {};
    config.kind = kind;
    config.tech = selected_tech;
    config.discoveryDurationMs = 1000U;
    config.callback = nfc_emulation_event_callback;
    config.userData = NULL;

    active_kind = kind;
#if FACTORY_WATCH_UI
    watch_has_shared = true;
#endif

    switch (kind) {
    case LILYGO_NFC_EMULATION_URL:
        config.templateName = "URL";
        config.url = kDefaultUrl;
        break;

    case LILYGO_NFC_EMULATION_TEXT:
        config.templateName = "Text";
        config.text = kDefaultText;
        break;

    case LILYGO_NFC_EMULATION_WIFI:
        config.templateName = "WiFi";
        config.wifiSsid = kDefaultWifiSsid;
        config.wifiPassword = kDefaultWifiPassword;
        config.wifiAuthenticationType = 0x0020U;
        config.wifiEncryptionType = 0x0010U;
        break;

    default:
        return false;
    }

    set_label_text(state_value, "Starting");
    set_label_text(template_value, template_short_name(kind));
    set_label_text(hint_value, pick_text("One moment", "Starting..."));
    update_controls();

    const bool started = hw_start_nfc_emulation(config);
    nfc_card_running = started;
    if (!started) {
        const LilyGoNfcEmulationStatus &status = LilyGoNfc.emulationStatus();
        update_emulation_view(LILYGO_NFC_EVENT_START_FAILED, status);
    } else {
        update_controls();
    }
    return started;
}

static void stop_emulation()
{
    if (nfc_card_running || LilyGoNfc.isRunning()) {
        nfc_card_running = false;
        hw_stop_nfc();
    }
    update_controls();
}

static void url_btn_cb(lv_event_t *e)
{
    (void)e;
    start_template(LILYGO_NFC_EMULATION_URL);
}

static void text_btn_cb(lv_event_t *e)
{
    (void)e;
    start_template(LILYGO_NFC_EMULATION_TEXT);
}

static void wifi_btn_cb(lv_event_t *e)
{
    (void)e;
    start_template(LILYGO_NFC_EMULATION_WIFI);
}

/* Rescan /nfc for saved captures and fill the picker dropdown. Every saved card
 * has a .txt dump; only cards with a URL/Text/Wi-Fi record also have a .replay, so
 * listing by .txt shows UID-only cards too (replaying one says it has no data). */
static void scan_captures(void)
{
    capture_count_n = capture_list(NFC_CATALOG, ".txt", capture_names, MAX_CAPTURES);
    if (!capture_dropdown) return;
    if (capture_count_n == 0) {
        lv_dropdown_set_options(capture_dropdown, "No captures");
        lv_obj_send_event(capture_dropdown, LV_EVENT_VALUE_CHANGED, NULL);
        return;
    }
    char opts[MAX_CAPTURES * 65];
    opts[0] = '\0';
    size_t used = 0;
    for (int i = 0; i < capture_count_n; i++) {
        used += snprintf(opts + used, sizeof(opts) - used, "%s%s",
                         i ? "\n" : "", capture_names[i]);
        if (used >= sizeof(opts)) break;
    }
    lv_dropdown_set_options(capture_dropdown, opts);
    lv_dropdown_set_selected(capture_dropdown, 0);
    /* The watch's picker row shows the choice in its own label, which only
     * follows the dropdown on VALUE_CHANGED: setting options alone left it stale. */
    lv_obj_send_event(capture_dropdown, LV_EVENT_VALUE_CHANGED, NULL);
}

/* Parse a capture file ("URL|...", "TEXT|...", "WIFI|ssid|pass") into the replay
 * buffers. basename picks /nfc/<basename>.replay; NULL falls back to _last. */
static bool load_replay(const char *basename)
{
    char path[96];
    if (basename && basename[0]) {
        capture_path(NFC_CATALOG, basename, ".replay", path, sizeof(path));
    } else {
        snprintf(path, sizeof(path), "/%s/_last.replay", NFC_CATALOG);
    }
    File f = SD.open(path, FILE_READ);
    if (!f && basename && basename[0]) {
        /* No replay sidecar (an ID-only card, or one saved before UID replay
         * existed): fall back to the .txt dump and present its UID. */
        char txt[96];
        capture_path(NFC_CATALOG, basename, ".txt", txt, sizeof(txt));
        File tf = SD.open(txt, FILE_READ);
        if (!tf) return false;
        char dump[512];
        size_t dn = tf.readBytes(dump, sizeof(dump) - 1);
        tf.close();
        dump[dn] = '\0';
        char *u = strstr(dump, "uid:");
        if (!u) return false;
        uint8_t len = parse_uid_hex(u + 4, replay_uid, sizeof(replay_uid));
        if (len != 4 && len != 7 && len != 10) return false;
        replay_uid_len = len;
        replay_kind = LILYGO_NFC_EMULATION_UID;
        return true;
    }
    if (!f) return false;
    char buf[400];
    size_t n = f.readBytes(buf, sizeof(buf) - 1);
    f.close();
    buf[n] = '\0';
    while (n && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) buf[--n] = '\0';

    char *bar = strchr(buf, '|');
    if (!bar) return false;
    *bar = '\0';
    const char *rest = bar + 1;

    if (strcmp(buf, "URL") == 0) {
        replay_kind = LILYGO_NFC_EMULATION_URL;
        strncpy(replay_url, rest, sizeof(replay_url) - 1);
        replay_url[sizeof(replay_url) - 1] = '\0';
    } else if (strcmp(buf, "TEXT") == 0) {
        replay_kind = LILYGO_NFC_EMULATION_TEXT;
        strncpy(replay_text, rest, sizeof(replay_text) - 1);
        replay_text[sizeof(replay_text) - 1] = '\0';
    } else if (strcmp(buf, "WIFI") == 0) {
        char *bar2 = strchr(rest, '|');
        if (!bar2) return false;
        *bar2 = '\0';
        replay_kind = LILYGO_NFC_EMULATION_WIFI;
        strncpy(replay_ssid, rest, sizeof(replay_ssid) - 1);
        replay_ssid[sizeof(replay_ssid) - 1] = '\0';
        strncpy(replay_pass, bar2 + 1, sizeof(replay_pass) - 1);
        replay_pass[sizeof(replay_pass) - 1] = '\0';
    } else if (strcmp(buf, "UID") == 0) {
        uint8_t len = parse_uid_hex(rest, replay_uid, sizeof(replay_uid));
        if (len != 4 && len != 7 && len != 10) return false;
        replay_uid_len = len;
        replay_kind = LILYGO_NFC_EMULATION_UID;
    } else {
        return false;
    }
    return true;
}

static void start_replay(void)
{
    if (nfc_card_running) {
        /* Toggle off, like tapping an active template again. */
        nfc_card_running = false;
        hw_stop_nfc();
        update_controls();
        set_label_text(state_value, "Stopped");
        set_label_text(hint_value, pick_text("Pick what to share", "Stopped."));
        return;
    }
    if (!hw_is_sd_insert()) {
        set_label_text(state_value, pick_text("Can't replay", "Idle"));
        set_label_text(hint_value, pick_text("Insert an SD card",
                                             "Insert an SD card to replay a capture."));
        return;
    }
    const char *basename = NULL;
    if (capture_dropdown && capture_count_n > 0) {
        uint16_t idx = lv_dropdown_get_selected(capture_dropdown);
        if (idx < (uint16_t)capture_count_n) basename = capture_names[idx];
    }
    if (!load_replay(basename)) {
        set_label_text(state_value, pick_text("Can't replay", "Idle"));
        if (basename) {
            /* A card saved with only its ID: there is no link, text or Wi-Fi to
             * put on the emulated tag, and the ID itself can't be emulated. */
            set_label_text(hint_value, pick_text("This card holds only an ID, no link, text or Wi-Fi",
                                                 "This card has no link, text or Wi-Fi to replay."));
        } else {
            set_label_text(hint_value, pick_text("Read a tag first",
                                                 "No saved capture to replay. Read a tag first."));
        }
        return;
    }

    LilyGoNfcEmulationConfig config = {};
    config.kind = replay_kind;
    config.tech = selected_tech;
    config.discoveryDurationMs = 1000U;
    config.callback = nfc_emulation_event_callback;
    config.userData = NULL;
    config.templateName = "Replay";
    switch (replay_kind) {
    case LILYGO_NFC_EMULATION_URL:
        config.url = replay_url;
        break;
    case LILYGO_NFC_EMULATION_TEXT:
        config.text = replay_text;
        break;
    case LILYGO_NFC_EMULATION_WIFI:
        config.wifiSsid = replay_ssid;
        config.wifiPassword = replay_pass;
        config.wifiAuthenticationType = 0x0020U;
        config.wifiEncryptionType = 0x0010U;
        break;
    case LILYGO_NFC_EMULATION_UID:
        config.uid = replay_uid;
        config.uidLen = replay_uid_len;
        break;
    default:
        return;
    }

    active_kind = replay_kind;
#if FACTORY_WATCH_UI
    watch_has_shared = true;
#endif
    set_label_text(state_value, "Starting");
    set_label_text(template_value, template_short_name(replay_kind));
    set_label_text(hint_value, replay_kind == LILYGO_NFC_EMULATION_UID
                   ? pick_text("Presenting card ID — works only on ID-only readers",
                               "Presenting UID. Works only where the reader checks the UID alone.")
                   : pick_text("Replaying capture", "Replaying saved capture..."));
    update_controls();

    const bool started = hw_start_nfc_emulation(config);
    nfc_card_running = started;
    if (!started) {
        const LilyGoNfcEmulationStatus &status = LilyGoNfc.emulationStatus();
        update_emulation_view(LILYGO_NFC_EVENT_START_FAILED, status);
    } else {
        update_controls();
    }
}

static void replay_btn_cb(lv_event_t *e)
{
    (void)e;
    start_replay();
    /* The row sits below the fold and the status card is the page's first: bring
     * it into view, or a tap on Replay looks like it did nothing. */
    if (page_container) lv_obj_scroll_to_y(page_container, 0, LV_ANIM_ON);
}

#if FACTORY_WATCH_UI
static void stop_btn_cb(lv_event_t *e)
{
    (void)e;
    /* start_template() stops the running template when asked for it again. */
    start_template(active_kind);
}
#endif

static void tech_dropdown_cb(lv_event_t *e)
{
    if (nfc_card_running) {
        if (tech_dropdown) {
            lv_dropdown_set_selected(tech_dropdown, selected_tech);
        }
        return;
    }
    lv_obj_t *dd = lv_event_get_target_obj(e);
    selected_tech = static_cast<LilyGoNfcEmulationTech>(lv_dropdown_get_selected(dd));
    set_label_text(tech_value, lilygoNfcEmulationTechName(selected_tech));
}

static void create_status_panel(int32_t height)
{
    lv_obj_t *status_panel = create_panel(page_container, height);
    lv_obj_set_style_pad_column(status_panel, short_wide_screen() ? 4 : 8, 0);
    lv_obj_set_flex_flow(status_panel, LV_FLEX_FLOW_ROW);
    state_value = create_metric(status_panel, "State", "Idle");
    template_value = create_metric(status_panel, "Template", "--");
    tech_value = create_metric(status_panel, "Tech", lilygoNfcEmulationTechName(selected_tech));
    count_value = create_metric(status_panel, "Count", "R0 F0");
}

static void create_short_controls()
{
    lv_obj_t *control_panel = create_panel(page_container, 38);
    lv_obj_set_style_pad_column(control_panel, 5, 0);
    lv_obj_set_flex_flow(control_panel, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(control_panel, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lv_obj_t *tech_title = lv_label_create(control_panel);
    lv_label_set_text(tech_title, "Tech");
    lv_obj_set_style_text_color(tech_title, UI_COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(tech_title, &lv_font_montserrat_12, 0);

    tech_dropdown = lv_dropdown_create(control_panel);
    lv_dropdown_set_options(tech_dropdown, "NFC-F T3T\nNFC-A T4T Exp\nMixed A/F");
    lv_dropdown_set_selected(tech_dropdown, selected_tech);
    lv_obj_set_size(tech_dropdown, lv_display_get_horizontal_resolution(NULL) <= 330 ? 112 : 138, 28);
    lv_obj_add_event_cb(tech_dropdown, tech_dropdown_cb, LV_EVENT_VALUE_CHANGED, NULL);
    add_to_group(tech_dropdown);

    url_btn = create_template_button(control_panel, "URL", url_btn_cb);
    text_btn = create_template_button(control_panel, "Text", text_btn_cb);
    wifi_btn = create_template_button(control_panel, "WiFi", wifi_btn_cb);

    capture_dropdown = lv_dropdown_create(control_panel);
    lv_dropdown_set_options(capture_dropdown, "No captures");
    lv_obj_set_size(capture_dropdown, 120, 28);
    add_to_group(capture_dropdown);
    replay_btn = create_template_button(control_panel, "Replay", replay_btn_cb);
}

static void create_large_controls(lv_obj_t *parent)
{
    lv_obj_t *control_panel = create_panel(parent, 0);
    lv_obj_set_size(control_panel, 172, LV_PCT(100));
    lv_obj_set_flex_grow(control_panel, 0);
    lv_obj_set_style_pad_row(control_panel, 8, 0);
    lv_obj_set_flex_flow(control_panel, LV_FLEX_FLOW_COLUMN);

    lv_obj_t *tech_title = lv_label_create(control_panel);
    lv_label_set_text(tech_title, "Technology");
    lv_obj_set_width(tech_title, LV_PCT(100));
    lv_obj_set_style_text_color(tech_title, UI_COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(tech_title, &lv_font_montserrat_12, 0);

    tech_dropdown = lv_dropdown_create(control_panel);
    lv_dropdown_set_options(tech_dropdown, "NFC-F T3T\nNFC-A T4T Exp\nMixed A/F");
    lv_dropdown_set_selected(tech_dropdown, selected_tech);
    lv_obj_set_size(tech_dropdown, LV_PCT(100), 34);
    lv_obj_add_event_cb(tech_dropdown, tech_dropdown_cb, LV_EVENT_VALUE_CHANGED, NULL);
    add_to_group(tech_dropdown);

    lv_obj_t *template_title = lv_label_create(control_panel);
    lv_label_set_text(template_title, "Templates");
    lv_obj_set_width(template_title, LV_PCT(100));
    lv_obj_set_style_text_color(template_title, UI_COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(template_title, &lv_font_montserrat_12, 0);

    url_btn = create_template_button(control_panel, "URL", url_btn_cb);
    text_btn = create_template_button(control_panel, "Text", text_btn_cb);
    wifi_btn = create_template_button(control_panel, "WiFi", wifi_btn_cb);

    lv_obj_t *cap_title = lv_label_create(control_panel);
    lv_label_set_text(cap_title, "Saved captures");
    lv_obj_set_width(cap_title, LV_PCT(100));
    lv_obj_set_style_text_color(cap_title, UI_COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(cap_title, &lv_font_montserrat_12, 0);

    capture_dropdown = lv_dropdown_create(control_panel);
    lv_dropdown_set_options(capture_dropdown, "No captures");
    lv_obj_set_size(capture_dropdown, LV_PCT(100), 34);
    add_to_group(capture_dropdown);

    replay_btn = create_template_button(control_panel, "Replay capture", replay_btn_cb);

    lv_obj_set_width(url_btn, LV_PCT(100));
    lv_obj_set_width(text_btn, LV_PCT(100));
    lv_obj_set_width(wifi_btn, LV_PCT(100));
    lv_obj_set_width(replay_btn, LV_PCT(100));
}

static lv_obj_t *create_payload_panel(lv_obj_t *parent)
{
    lv_obj_t *payload_panel = create_panel(parent, 0);
    lv_obj_set_style_pad_row(payload_panel, short_wide_screen() ? 4 : 8, 0);
    lv_obj_set_flex_flow(payload_panel, LV_FLEX_FLOW_COLUMN);

    lv_obj_t *title = lv_label_create(payload_panel);
    lv_label_set_text(title, "Payload");
    lv_obj_set_width(title, LV_PCT(100));
    lv_obj_set_style_text_color(title, UI_COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_12, 0);

    payload_value = lv_label_create(payload_panel);
    lv_label_set_text(payload_value, "--");
    lv_obj_set_width(payload_value, LV_PCT(100));
    lv_obj_set_height(payload_value, 1);
    lv_obj_set_flex_grow(payload_value, 1);
    lv_label_set_long_mode(payload_value, short_wide_screen() ? LV_LABEL_LONG_DOT : LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_color(payload_value, UI_COLOR_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_font(payload_value, short_wide_screen() ? &lv_font_montserrat_12 : &lv_font_montserrat_14, 0);

    hint_value = lv_label_create(payload_panel);
    lv_label_set_text(hint_value, "Choose URL, Text or WiFi to start.");
    lv_obj_set_width(hint_value, LV_PCT(100));
    lv_label_set_long_mode(hint_value, short_wide_screen() ? LV_LABEL_LONG_DOT : LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_color(hint_value, UI_COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(hint_value, &lv_font_montserrat_12, 0);

    return payload_panel;
}

static void build_short_layout()
{
    create_status_panel(42);
    create_short_controls();
    create_payload_panel(page_container);
}

static void build_large_layout()
{
    create_status_panel(68);

    lv_obj_t *body = create_plain_container(page_container, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(body, 10, 0);

    create_large_controls(body);

    lv_obj_t *payload_panel = create_payload_panel(body);
    lv_obj_set_size(payload_panel, 1, LV_PCT(100));
    lv_obj_set_flex_grow(payload_panel, 1);
}

#if FACTORY_WATCH_UI
/* One scrolling list: what's happening, the actions, then the details. */
static void build_watch_layout()
{
    lv_obj_t *status_card = ui_create_card(page_container, NULL);
    state_value = lv_label_create(status_card);
    lv_label_set_text(state_value, "Ready");
    lv_obj_set_width(state_value, LV_PCT(100));
    lv_label_set_long_mode(state_value, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_color(state_value, UI_COLOR_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_font(state_value, UI_FONT_BODY, 0);

    hint_value = lv_label_create(status_card);
    lv_label_set_text(hint_value, "Pick what to share");
    lv_obj_set_width(hint_value, LV_PCT(100));
    lv_label_set_long_mode(hint_value, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_color(hint_value, UI_COLOR_TEXT_SECONDARY, 0);
    lv_obj_set_style_text_font(hint_value, UI_FONT_CAPTION, 0);

    url_row = ui_create_card_action(page_container, LV_SYMBOL_UPLOAD, "Share link", url_btn_cb);
    text_row = ui_create_card_action(page_container, LV_SYMBOL_EDIT, "Share text", text_btn_cb);
    wifi_row = ui_create_card_action(page_container, LV_SYMBOL_WIFI, "Share Wi-Fi", wifi_btn_cb);

    /* Pick a saved capture, then replay it. */
    lv_obj_t *cap_card = ui_create_card(page_container, NULL);
    lv_obj_t *cap_row = ui_create_card_picker(cap_card, LV_SYMBOL_SD_CARD, "Capture",
                                              "No captures", 0, NULL);
    capture_dropdown = lv_obj_get_child(cap_row, lv_obj_get_child_count(cap_row) - 1);
    replay_row = ui_create_card_action(page_container, LV_SYMBOL_COPY, "Replay capture", replay_btn_cb);
    stop_row = ui_create_card_action(page_container, LV_SYMBOL_STOP, "Stop", stop_btn_cb);

    /* Same option order as the other boards' dropdown, so the index is the tech. */
    lv_obj_t *card = ui_create_card(page_container, NULL);
    tech_row = ui_create_card_picker(card, LV_SYMBOL_SETTINGS, "Card type",
                                     "Type F\nType A (test)\nType A + F",
                                     (uint8_t)selected_tech, tech_dropdown_cb);
    tech_dropdown = lv_obj_get_child(tech_row, lv_obj_get_child_count(tech_row) - 1);

    sharing_row = ui_create_card_info(card, LV_SYMBOL_UPLOAD, "Sharing", "--");
    template_value = lv_obj_get_child(sharing_row, lv_obj_get_child_count(sharing_row) - 1);
    reads_row = ui_create_card_info(card, LV_SYMBOL_EYE_OPEN, "Times read", "0");
    count_value = lv_obj_get_child(reads_row, lv_obj_get_child_count(reads_row) - 1);

    /* A link or text can be long: it gets its own card and wraps. */
    content_card = ui_create_card(page_container, "Content");
    payload_value = lv_label_create(content_card);
    lv_label_set_text(payload_value, "--");
    lv_obj_set_width(payload_value, LV_PCT(100));
    lv_label_set_long_mode(payload_value, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_color(payload_value, UI_COLOR_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_font(payload_value, UI_FONT_SMALL, 0);

    tech_value = NULL;   /* The picker row shows the type. */
}
#endif

static void back_event_handler(lv_event_t *e)
{
    (void)e;
    stop_emulation();
    if (page_container) {
        ui_destroy_app_page(page_container);
        page_container = NULL;
    }
    state_value = NULL;
    template_value = NULL;
    tech_value = NULL;
    count_value = NULL;
    payload_value = NULL;
    hint_value = NULL;
    tech_dropdown = NULL;
    url_btn = NULL;
    text_btn = NULL;
    wifi_btn = NULL;
    replay_btn = NULL;
    capture_dropdown = NULL;
#if FACTORY_WATCH_UI
    url_row = NULL;
    text_row = NULL;
    wifi_row = NULL;
    replay_row = NULL;
    stop_row = NULL;
    tech_row = NULL;
    sharing_row = NULL;
    reads_row = NULL;
    content_card = NULL;
    watch_has_shared = false;
#endif
    menu_show();
}

void ui_nfc_emulation_enter(lv_obj_t *parent)
{
    page_container = ui_create_app_page(parent, "NFC Card", back_event_handler);
#if FACTORY_WATCH_UI
    /* The shared page layout as it is: no resized nav, no fixed height. */
    build_watch_layout();
#else
    apply_round_safe_area(page_container);

    lv_obj_set_style_pad_left(page_container, round_safe_screen() ? 32 : 6, 0);
    lv_obj_set_style_pad_right(page_container, round_safe_screen() ? 32 : 6, 0);
    lv_obj_set_style_pad_top(page_container, round_safe_screen() ? 14 : 4, 0);
    lv_obj_set_style_pad_bottom(page_container, round_safe_screen() ? 8 : 4, 0);
    lv_obj_set_style_pad_row(page_container, panel_gap(), 0);
    lv_obj_set_style_pad_column(page_container, panel_gap(), 0);

    if (short_wide_screen()) {
        build_short_layout();
    } else {
        build_large_layout();
    }
#endif

    scan_captures();
    update_controls();
}

void ui_nfc_emulation_exit(lv_obj_t *parent)
{
    (void)parent;
    stop_emulation();
}

/* Holds the NFC front-end while open; it emulates only while sharing. */
app_t ui_nfc_emulation_main = {
    .setup_func_cb = ui_nfc_emulation_enter,
    .exit_func_cb  = ui_nfc_emulation_exit,
    .user_data     = nullptr,
    .resources     = nfc_app_resources,
};

#else

#if FACTORY_WATCH_UI
static lv_obj_t *stub_page = NULL;

static void stub_back_event_handler(lv_event_t *e)
{
    (void)e;
    if (stub_page) {
        ui_destroy_app_page(stub_page);
        stub_page = NULL;
    }
    menu_show();
}
#endif

void ui_nfc_emulation_enter(lv_obj_t *parent)
{
#if FACTORY_WATCH_UI
    /* The simulator has no NFC chip: a page that says so, with the usual back. */
    stub_page = ui_create_app_page(parent, "NFC Card", stub_back_event_handler);
    lv_obj_t *card = ui_create_card(stub_page, NULL);
    lv_obj_t *label = lv_label_create(card);
    lv_label_set_text(label, "Card emulation needs the watch");
    lv_obj_set_width(label, LV_PCT(100));
    lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_color(label, UI_COLOR_TEXT_PRIMARY, 0);
    lv_obj_set_style_text_font(label, UI_FONT_BODY, 0);
#else
    (void)parent;
#endif
}

void ui_nfc_emulation_exit(lv_obj_t *parent)
{
    (void)parent;
}

/* The simulator's page holds NFC too, so its lease is the watch's. */
app_t ui_nfc_emulation_main = {
    .setup_func_cb = ui_nfc_emulation_enter,
    .exit_func_cb  = ui_nfc_emulation_exit,
    .user_data     = nullptr,
    .resources     = nfc_app_resources,
};

#endif
