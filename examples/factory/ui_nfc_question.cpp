/**
 * @file  ui_nfc_question.cpp
 * @brief A tag with the data of a Wi-Fi network was read: asks whether to join it. The page of the reader is ui_nfc.cpp;
 *        this can be asked over any other app, too.
 */
#include <LilyGoLog.h>
#include "ui_define.h"
#include "services/wifi/wifi_resource.h"   /* wifi_switch_turn_on */
#include "shell/lit_while_shown.h"

/* The simulator has no reader, but the question (docs/web-api.md, Test hooks). */
#if !defined(EXCLUDE_NFC)

static lv_obj_t *msgbox = NULL;

static void goto_connect_wifi_event_cb(lv_event_t *e)
{
    lv_obj_t *btn = lv_event_get_target_obj(e);
    lv_obj_t *label = lv_obj_get_child(btn, 0);
    const char *text = lv_label_get_text(label);
    LILYGO_LOG_PRINTF("Button %s clicked\n", text);

    if (strcmp(text, "Close") == 0) {
        if (msgbox) { destroy_msgbox(msgbox); msgbox = NULL; }
    } else {
        wifi_conn_params_t *params = (wifi_conn_params_t *)lv_event_get_user_data(e);
        if (params) {
            wifi_switch_turn_on();      /* joining the tag's network is turning Wi-Fi on */
            hw_set_wifi_connect(*params);
        }
        if (msgbox) { destroy_msgbox(msgbox); msgbox = NULL; }
        ui_show_wifi_process_bar();
    }
}

void ui_nfc_pop_up(wifi_conn_params_t &params)
{
    if (msgbox) return;

    static const char *btns[] = {"Connect", "Close", ""};
    char msg_txt[128];
    snprintf(msg_txt, sizeof(msg_txt), "Connect to \"%s\"?", params.ssid);
    msgbox = create_msgbox(lv_scr_act(), "NFC WiFi", msg_txt, btns,
                           goto_connect_wifi_event_cb, &params);
    if (msgbox) keep_display_lit_while_shown(msgbox);       /* the tag is there, and somebody holds it */
}

#endif /* !EXCLUDE_NFC */
