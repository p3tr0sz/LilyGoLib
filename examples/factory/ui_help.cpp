/**
 * @file      ui_help.cpp
 * @brief     On-device Help app. Lists a short "what this does" blurb for every registered app,
 *            read straight from the app registry (ui_app_help_for in ui_main.cpp) — so it covers
 *            all apps and works with no SD card. Authoring a blurb is editing app_help[] there.
 *            The web desktop's "?" button has its own wording in /sd/web/help.txt.
 */
#include "ui_define.h"
#include "ui_watch_shell.h"

#if FACTORY_WEB

static lv_obj_t *page_container = NULL;
static lv_obj_t *list_cont = NULL;

static void rebuild_list(void)
{
    if (!list_cont) return;
    lv_obj_clean(list_cont);

    int shown = 0;
    uint32_t count = ui_app_registry_count();
    for (uint32_t i = 0; i < count; i++) {
        const ui_app_entry_t *entry = ui_app_registry_get(i);
        if (!entry || !entry->name) continue;
        const char *blurb = ui_app_help_for(entry->name);
        if (!blurb || !blurb[0]) continue;   /* no blurb -> nothing useful to show */

        lv_obj_t *card = lv_obj_create(list_cont);
        lv_obj_set_width(card, lv_pct(100));
        lv_obj_set_height(card, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_all(card, 8, 0);
        lv_obj_set_style_pad_row(card, 2, 0);

        lv_obj_t *name = lv_label_create(card);
        lv_label_set_text(name, entry->name);

        lv_obj_t *desc = lv_label_create(card);
        lv_label_set_long_mode(desc, LV_LABEL_LONG_WRAP);
        lv_obj_set_width(desc, lv_pct(100));
        lv_label_set_text(desc, blurb);
        shown++;
    }

    if (!shown) {
        lv_obj_t *hint = lv_label_create(list_cont);
        lv_label_set_long_mode(hint, LV_LABEL_LONG_WRAP);
        lv_obj_set_width(hint, lv_pct(100));
        lv_label_set_text(hint, "No help entries found.");
    }
}

static void back_event_handler(lv_event_t *e)
{
    LV_UNUSED(e);
    if (page_container) ui_destroy_app_page(page_container);
    page_container = list_cont = NULL;
    menu_show();
}

static void ui_help_enter(lv_obj_t *parent)
{
    page_container = ui_create_app_page(parent, "Help", back_event_handler);
    lv_obj_set_flex_flow(page_container, LV_FLEX_FLOW_COLUMN);

    list_cont = lv_obj_create(page_container);
    lv_obj_set_width(list_cont, lv_pct(100));
    lv_obj_set_flex_grow(list_cont, 1);
    lv_obj_set_flex_flow(list_cont, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(list_cont, 6, 0);

    rebuild_list();
}

static void ui_help_exit(lv_obj_t *parent)
{
    LV_UNUSED(parent);
    page_container = list_cont = NULL;
}

app_t ui_help_main = {
    .setup_func_cb = ui_help_enter,
    .exit_func_cb = ui_help_exit,
    .user_data = NULL,
};

#endif /* FACTORY_WEB */
