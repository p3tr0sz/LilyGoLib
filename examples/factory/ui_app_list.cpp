/**
 * @file      ui_app_list.cpp
 * @license   MIT
 * @date      2026-11-03
 *
 * App list opened by swiping up on the watch face, in two levels: the
 * categories first (WiFi, Bluetooth, RF...), then the apps of the one tapped.
 * No list is longer than its category, and the apps of only one have rows.
 * A row is at least a finger high and grows with its text.
 * Swiping right goes back a level: from a category to the categories, from
 * those to the face. On either level, long-press a row and drag it to change
 * the order, which is saved.
 */
#include "ui_define.h"
#include "ui_watch_shell.h"
#include "ui_app_list_page.h"
#include "ui_app_list_row.h"
#include "wiring/dark_display_wiring.h"
#include "apps/app_list.h"
#include "core/app/app_arranging.h"
#include "ui_kit/press_end.h"
#include "core/app/app_groups.h"
#include "core/app/category_order.h"
#include "ui_kit/back_swipe.h"
#include "services/saved_app_order/saved_app_order.h"

#if FACTORY_WATCH_UI

/* Drag to reorder: a long press lifts a row, it follows the finger, and a gap
 * shows where it will land; the list scrolls when the finger nears its top or
 * bottom. The order is saved as app ids (services/saved_app_order), so it
 * survives power off and new apps. */
#define APP_LIST_DRAG_EDGE     70    /* Finger this close to the list's edge scrolls it */
#define APP_LIST_DRAG_STEP     12    /* px scrolled per input read */

/* Rows are shown as pictures of themselves while nothing about them changes
 * (ui_row_cache.cpp): a scroll frame then copies images instead of redrawing
 * icons and text. Pictures are made a row at a time for the rows on and near
 * the screen, 66 KB of PSRAM or more each, at most APP_LIST_PICTURES of them. */
#define APP_LIST_PICTURES         16
#define APP_LIST_PICTURE_TICK_MS  30
#define APP_LIST_PICTURE_REACH    (5 * (APP_LIST_ROW_H + APP_LIST_ROW_GAP))   /* px beyond the screen */

/* The apps of a category lie over the categories, so these show under them while a finger moves the page aside. */
static AppListPage categories_page, apps_page;

/* The category whose apps are listed, a pointer from app_category_name() (never
 * freed); NULL while the categories themselves are listed. */
static const char *open_category = NULL;

static AppListPage &shown_page(void)
{
    return open_category ? apps_page : categories_page;
}

static void app_list_fill_soon(void);
static void fill_categories_in_place(void);

#define APP_LIST_HANDLE_W      110   /* Arrange mode: the row's right end that drags */

static struct {
    lv_obj_t *row;            /* Lifted row, floating above the list */
    lv_obj_t *gap;            /* Placeholder where it will land */
    int32_t lifted_from;      /* Its place in the list before */
    int32_t grab_dy;          /* Finger y minus the row's top when lifted */
    bool swallow_click;       /* The release after a drag must not open the app */
} drag;

/* What the rows stand for, from top to bottom: apps, or names of categories. */
template <typename Row> static size_t rows_in_order(Row *rows, size_t max)
{
    size_t count = 0;
    uint32_t children = lv_obj_get_child_count(shown_page().scroll);
    for (uint32_t i = 0; i < children && count < max; i++) {
        void *of_row = lv_obj_get_user_data(lv_obj_get_child(shown_page().scroll, i));
        if (of_row) rows[count++] = static_cast<Row>(of_row);
    }
    return count;
}

static bool save_app_rows(void)
{
    const AppDescription *rows[AppRegistry::CAPACITY];
    const size_t count = rows_in_order(rows, AppRegistry::CAPACITY);
    return save_arranged_apps(saved_app_order(), APP_LIST, APP_LIST_SIZE, rows, count);
}

static bool save_category_rows(void)
{
    const char *rows[APP_CATEGORY_COUNT];
    const size_t count = rows_in_order(rows, APP_CATEGORY_COUNT);
    return save_arranged_categories(saved_category_order(), rows, count);
}

static void app_list_save_order(void)
{
    if (open_category ? save_app_rows() : save_category_rows()) {
        if (open_category) fill_categories_in_place();      /* they name their apps in this order */
        return;
    }
    app_list_fill_soon();       /* the order that counts now */
    ui_toast("The new order was not saved");
}

static void drag_place_row(lv_obj_t *row, int32_t finger_y)
{
    int32_t top = finger_y - drag.grab_dy;
    lv_obj_set_y(row, top - shown_page().scroll->coords.y1 -
                 lv_obj_get_style_pad_top(shown_page().scroll, LV_PART_MAIN));

    /* The gap goes before the first row whose centre is below the lifted one's. */
    int32_t centre = top + lv_obj_get_height(row) / 2;
    uint32_t target = 0;
    uint32_t children = lv_obj_get_child_count(shown_page().scroll);
    for (uint32_t i = 0; i < children; i++) {
        lv_obj_t *child = lv_obj_get_child(shown_page().scroll, i);
        if (child == row || child == drag.gap || !lv_obj_get_user_data(child)) continue;
        if ((child->coords.y1 + child->coords.y2) / 2 < centre) target++;
    }
    if (lv_obj_get_index(drag.gap) != (int32_t)target) lv_obj_move_to_index(drag.gap, target);
}

static void drag_lift(lv_obj_t *row, lv_indev_t *indev)
{
    lv_point_t point;
    lv_indev_get_point(indev, &point);
    drag.row = row;
    drag.lifted_from = lv_obj_get_index(row);
    drag.grab_dy = point.y - row->coords.y1;

    /* A gap the size of the row keeps the others in place. */
    drag.gap = lv_obj_create(shown_page().scroll);
    lv_obj_remove_style_all(drag.gap);
    lv_obj_set_size(drag.gap, LV_PCT(100), lv_obj_get_height(row));
    lv_obj_set_style_radius(drag.gap, APP_LIST_ROW_H / 2, 0);
    lv_obj_set_style_border_width(drag.gap, 2, 0);
    lv_obj_set_style_border_color(drag.gap, UI_COLOR_DIVIDER, 0);
    lv_obj_remove_flag(drag.gap, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_move_to_index(drag.gap, drag.lifted_from);

    /* The row floats above the others (last child draws on top). It doesn't
     * pass vertical drags on, so the list doesn't scroll under the finger. */
    lv_obj_add_flag(row, LV_OBJ_FLAG_FLOATING);
    lv_obj_remove_flag(row, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLL_CHAIN_HOR | LV_OBJ_FLAG_SCROLL_CHAIN_VER));
    lv_obj_move_to_index(row, -1);
    lv_obj_set_style_border_width(row, 3, 0);
    lv_obj_set_style_border_color(row, UI_COLOR_ACCENT, 0);
    lv_obj_set_style_shadow_width(row, 24, 0);
    lv_obj_set_style_shadow_color(row, lv_color_black(), 0);
    lv_obj_set_style_shadow_opa(row, LV_OPA_70, 0);
    lv_obj_set_style_bg_color(row, UI_COLOR_CARD_FOCUS, 0);
    drag_place_row(row, point.y);
    hw_feedback();
}

static void drag_drop(void)
{
    /* The display went dark under the finger, and nobody chose the place where the row is now. Not whenever the touch is
     * taken away: the back swipe does that to a drag that began a little to the right, and that one was finished. */
    if (dark_display().is_dark()) lv_obj_move_to_index(drag.gap, drag.lifted_from);
    lv_obj_t *row = drag.row;
    int32_t index = lv_obj_get_index(drag.gap);
    lv_obj_delete(drag.gap);
    drag.gap = NULL;
    drag.row = NULL;

    lv_obj_remove_flag(row, LV_OBJ_FLAG_FLOATING);
    lv_obj_add_flag(row, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLL_CHAIN_HOR | LV_OBJ_FLAG_SCROLL_CHAIN_VER));
    lv_obj_move_to_index(row, index);
    lv_obj_set_style_border_width(row, 0, 0);
    lv_obj_set_style_shadow_width(row, 0, 0);
    lv_obj_set_style_bg_color(row, UI_COLOR_CARD_BG, 0);
    lv_obj_remove_state(row, LV_STATE_PRESSED);
    app_list_save_order();
}

static void open_what_the_row_stands_for(lv_obj_t *row)
{
    void *of_row = lv_obj_get_user_data(row);
    if (open_category) {
        watch_shell_launch(*static_cast<const AppDescription *>(of_row), WATCH_VIEW_LIST);
        return;
    }
    if (watch_shell_input_guard_active()) return;
    open_category = static_cast<const char *>(of_row);
    app_list_fill_soon();
}

static void app_list_row_event_cb(lv_event_t *e)
{
    lv_obj_t *row = lv_event_get_current_target_obj(e);
    lv_indev_t *indev = lv_indev_active();
    lv_event_code_t code = lv_event_get_code(e);

    if (press_end(code) != PressEnd::None && drag.row == row) {
        drag_drop();
        drag.swallow_click = true;
        return;
    }

    switch (code) {
    case LV_EVENT_LONG_PRESSED:
        if (!drag.row && indev) drag_lift(row, indev);
        break;
    case LV_EVENT_PRESSING: {
        if (drag.row != row || !indev) break;
        lv_point_t point;
        lv_indev_get_point(indev, &point);
        /* Near the list's top or bottom edge, scroll it towards the finger. */
        lv_area_t area;
        lv_obj_get_coords(shown_page().scroll, &area);
        int32_t step = 0;
        if (point.y < area.y1 + APP_LIST_DRAG_EDGE) {
            step = LV_MIN(APP_LIST_DRAG_STEP, lv_obj_get_scroll_top(shown_page().scroll));
        } else if (point.y > area.y2 - APP_LIST_DRAG_EDGE) {
            step = -LV_MIN(APP_LIST_DRAG_STEP, lv_obj_get_scroll_bottom(shown_page().scroll));
        }
        if (step) {
            lv_obj_scroll_by(shown_page().scroll, 0, step, LV_ANIM_OFF);
            lv_obj_update_layout(shown_page().scroll);
        }
        drag_place_row(row, point.y);
        break;
    }
    case LV_EVENT_CLICKED:
        if (drag.swallow_click) {
            drag.swallow_click = false;
            break;
        }
        if (shown_page().arranging) {
            ui_toast("Drag the handle to move");
            break;
        }
        open_what_the_row_stands_for(row);
        break;
    case LV_EVENT_PRESSED:
        drag.swallow_click = false;
        /* Arrange mode: the handle lifts the row at once; the rest scrolls. */
        if (shown_page().arranging && !drag.row && indev) {
            lv_point_t point;
            lv_indev_get_point(indev, &point);
            if (point.x >= row->coords.x2 - APP_LIST_HANDLE_W) drag_lift(row, indev);
        }
        break;
    default:
        break;
    }
}

/* An app's row: its summary as the hint. */
static void app_list_add_app_row(lv_obj_t *parent, const AppDescription &app)
{
    lv_obj_t *row = app_list_row_create(parent, (const lv_image_dsc_t *)app.icon, app_category_name(app.category),
                                        app.name, app.summary);
    lv_obj_set_user_data(row, (void *)&app);
    lv_obj_add_event_cb(row, app_list_row_event_cb, LV_EVENT_ALL, NULL);
}

/* A category's row: the icon of its first app, its apps' names as the hint
 * and how many there are before the handle. */
static void app_list_add_category_row(lv_obj_t *parent, const app_group_t *group,
                                      const AppDescription *const *ordered, const uint32_t *members)
{
    char names[160] = "";
    size_t used = 0;
    for (uint32_t i = 0; i < group->apps && used < sizeof(names) - 1; i++) {
        int wrote = lv_snprintf(names + used, sizeof(names) - used, "%s%s", i ? ", " : "", ordered[members[i]]->name);
        if (wrote < 0) break;
        used += (size_t)wrote;
    }
    char count[8];
    lv_snprintf(count, sizeof(count), "%u", (unsigned)group->apps);
    lv_obj_t *row = app_list_row_create(parent, (const lv_image_dsc_t *)ordered[group->first]->icon, group->category,
                                        group->category, names);
    lv_obj_move_to_index(app_list_add_end_label(row, count), -2);
    lv_obj_set_user_data(row, (void *)group->category);
    lv_obj_add_event_cb(row, app_list_row_event_cb, LV_EVENT_ALL, NULL);
}

/* Keeps each row in the right form: live while pressed, dragged or in arrange
 * mode, its picture otherwise. Then makes one missing picture, nearest the
 * screen first, giving up the farthest one when the budget is used. */
static void app_list_picture_tick(lv_timer_t *timer)
{
    LV_UNUSED(timer);
    const AppListPage &page = shown_page();
    if (!lv_obj_is_visible(page.scroll)) return;

    lv_obj_t *wanted = NULL, *farthest = NULL;
    int32_t wanted_distance = APP_LIST_PICTURE_REACH + 1, farthest_distance = -1;
    uint32_t pictures = 0;
    uint32_t children = lv_obj_get_child_count(page.scroll);
    for (uint32_t i = 0; i < children; i++) {
        lv_obj_t *row = lv_obj_get_child(page.scroll, i);
        if (!lv_obj_get_user_data(row) || lv_obj_has_flag(row, LV_OBJ_FLAG_HIDDEN)) continue;
        bool live = page.arranging || row == drag.row || lv_obj_has_state(row, LV_STATE_PRESSED);
        if (ui_row_cache_shown(row) == live) ui_row_cache_show(row, !live);

        int32_t distance = app_list_page_row_distance(page, row);
        if (ui_row_cache_has(row)) {
            pictures++;
            if (distance > farthest_distance) {
                farthest = row;
                farthest_distance = distance;
            }
        } else if (!live && distance < wanted_distance) {
            wanted = row;
            wanted_distance = distance;
        }
    }
    if (!wanted) return;
    if (pictures >= APP_LIST_PICTURES) {
        if (farthest_distance <= wanted_distance) return;
        ui_row_cache_drop(farthest);
    }
    if (ui_row_cache_capture(wanted)) ui_row_cache_show(wanted, true);
}

static void app_list_set_arranging(AppListPage &page, bool on)
{
    const bool has_apps = &page == &apps_page;
    page.arranging = on;
    app_list_page_drop_pictures(page);   /* beside the handle a hint may need another line */
    uint32_t children = lv_obj_get_child_count(page.scroll);
    for (uint32_t i = 0; i < children; i++) {
        lv_obj_t *row = lv_obj_get_child(page.scroll, i);
        if (!lv_obj_get_user_data(row)) continue;
        lv_obj_set_flag(lv_obj_get_child(row, -1), LV_OBJ_FLAG_HIDDEN, !on);
        if (!has_apps) lv_obj_set_flag(lv_obj_get_child(row, -2), LV_OBJ_FLAG_HIDDEN, on);     /* how many apps */
    }
    app_list_shorten_hints(page.scroll);
    lv_label_set_text(page.arrange_label, on ? "Done" : has_apps ? "Arrange apps" : "Arrange categories");
    lv_obj_set_style_bg_color(page.arrange_row, on ? UI_COLOR_ACCENT : UI_COLOR_CARD_BG, 0);
    lv_obj_set_style_text_color(page.arrange_label, on ? lv_color_black() : UI_COLOR_TEXT_PRIMARY, 0);
}

static void arrange_row_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    app_list_set_arranging(shown_page(), !shown_page().arranging);
    hw_feedback();
}

/* The visible way into reordering (a long press is a shortcut, never the only
 * way: watch-ux-guidelines.md 2.4). */
static void app_list_add_arrange_row(AppListPage &page)
{
    lv_obj_t *row = lv_obj_create(page.scroll);
    lv_obj_set_size(row, LV_PCT(100), APP_LIST_ROW_H);
    lv_obj_add_style(row, &ui_styles.card, 0);
    lv_obj_set_style_bg_opa(row, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(row, UI_COLOR_CARD_FOCUS, LV_STATE_PRESSED);
    lv_obj_set_style_border_width(row, 0, 0);
    lv_obj_set_style_radius(row, APP_LIST_ROW_H / 2, 0);
    lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(row, arrange_row_cb, LV_EVENT_CLICKED, NULL);
    page.arrange_label = lv_label_create(row);
    lv_obj_set_style_text_font(page.arrange_label, &lv_font_montserrat_28, 0);
    lv_obj_center(page.arrange_label);
    page.arrange_row = row;
    app_list_set_arranging(page, false);
}

std::vector<const char *> watch_app_category_order(void)
{
    return categories_in_order(saved_category_order().ids());
}

size_t watch_app_list_order(const AppDescription **out, size_t max)
{
    return apps_in_order(app_catalog(), saved_app_order().ids(), out, max);
}

/* The page without rows, and without what belonged to them. */
static void clear_rows(AppListPage &page)
{
    app_list_page_drop_pictures(page);
    lv_obj_clean(page.scroll);
    page.arrange_row = NULL;
    page.arrange_label = NULL;
    page.arranging = false;
}

static void show_rows_from_top(AppListPage &page)
{
    app_list_shorten_hints(page.scroll);
    lv_obj_scroll_to_y(page.scroll, 0, LV_ANIM_OFF);
    lv_obj_update_layout(page.scroll);
    page.bar_color = UI_COLOR_ACCENT;
    app_list_page_measure_bar(page);    /* the list's length changed */
    lv_obj_invalidate(page.scroll);
}

/* The apps in the list's order, and the category of each. */
struct ListedApps {
    const AppDescription *apps[AppRegistry::CAPACITY];
    const char *categories[AppRegistry::CAPACITY];
    uint32_t count;

    ListedApps() : count((uint32_t)watch_app_list_order(apps, AppRegistry::CAPACITY))
    {
        for (uint32_t i = 0; i < count; i++) categories[i] = app_category_name(apps[i]->category);
    }
};

static void fill_categories(void)
{
    clear_rows(categories_page);
    const ListedApps listed;
    uint32_t members[AppRegistry::CAPACITY];
    const std::vector<const char *> order = watch_app_category_order();
    app_group_t groups[APP_CATEGORY_COUNT];
    const uint32_t n = app_groups_list(listed.categories, listed.count, order.data(), (uint32_t)order.size(), groups, APP_CATEGORY_COUNT);
    for (uint32_t g = 0; g < n; g++) {
        app_group_members(listed.categories, listed.count, groups[g].category, members, AppRegistry::CAPACITY);
        app_list_add_category_row(categories_page.scroll, &groups[g], listed.apps, members);
    }
    if (n > 1) app_list_add_arrange_row(categories_page);
    show_rows_from_top(categories_page);
}

static void fill_categories_in_place(void)
{
    const int32_t scrolled = lv_obj_get_scroll_y(categories_page.scroll);
    fill_categories();
    lv_obj_scroll_to_y(categories_page.scroll, scrolled, LV_ANIM_OFF);
}

static void fill_apps(void)
{
    clear_rows(apps_page);
    const ListedApps listed;
    uint32_t members[AppRegistry::CAPACITY];
    const uint32_t n = app_group_members(listed.categories, listed.count, open_category, members, AppRegistry::CAPACITY);
    for (uint32_t i = 0; i < n; i++) app_list_add_app_row(apps_page.scroll, *listed.apps[members[i]]);
    if (n > 1) app_list_add_arrange_row(apps_page);
    lv_label_set_text_fmt(apps_page.title_label, LV_SYMBOL_LEFT "  %s", open_category);
    show_rows_from_top(apps_page);
}

static void app_list_fill_async_cb(void *unused)
{
    LV_UNUSED(unused);
    if (drag.row) drag_drop();
    if (!open_category) {
        fill_categories();
        return;
    }
    lv_obj_remove_flag(apps_page.root, LV_OBJ_FLAG_HIDDEN);     /* first, or its rows are not laid out */
    fill_apps();
    app_list_page_drop_hidden_pictures(categories_page);
}

/* From a row's own event: the rows are built once the event is over, since that deletes the ones from before. */
static void app_list_fill_soon(void)
{
    lv_async_call_cancel(app_list_fill_async_cb, NULL);
    lv_async_call(app_list_fill_async_cb, NULL);
    hw_feedback();
}

/* The categories are under it, as they were left. */
static void close_category(void)
{
    if (drag.row) drag_drop();
    lv_async_call_cancel(app_list_fill_async_cb, NULL);
    open_category = NULL;
    lv_obj_add_flag(apps_page.root, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_x(apps_page.root, 0);
    clear_rows(apps_page);
}

bool app_list_back(void)
{
    if (!open_category) return false;
    close_category();
    hw_feedback();
    return true;
}

static void leave_category_cb(lv_event_t *e)
{
    LV_UNUSED(e);
    app_list_back();
}

/* The UI Style changed in Settings: build the rows again in the new colours,
 * so the switch is live with no reopen or restart. */
void ui_app_list_restyle(void)
{
    if (!categories_page.root) return;
    if (drag.row) drag_drop();
    fill_categories();
    if (open_category) fill_apps();
}

/* Two ways back to the categories: the arrow in the title, which can be seen, and the swipe right (a gesture is never the
 * only way: watch-ux-guidelines.md 2.4). */
static void create_apps_page(void)
{
    app_list_page_create(apps_page, categories_page.root);
    lv_obj_add_flag(apps_page.root, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(apps_page.title, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(apps_page.title, leave_category_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_t *back_target = lv_obj_create(apps_page.root);
    lv_obj_add_flag(back_target, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(back_target, leave_category_cb, LV_EVENT_CLICKED, NULL);
    ui_enable_edge_swipe_back(apps_page.root, back_target);
}

lv_obj_t *app_list_create(lv_obj_t *parent)
{
    app_list_page_create(categories_page, parent);
    lv_label_set_text(categories_page.title_label, "Apps");
    lv_obj_remove_flag(categories_page.title, LV_OBJ_FLAG_CLICKABLE);
    fill_categories();
    create_apps_page();
    lv_timer_create(app_list_picture_tick, APP_LIST_PICTURE_TICK_MS, NULL);
    return categories_page.root;
}


void app_list_update(void)
{
    if (!categories_page.root) return;
    struct tm timeinfo = {0};
    hw_get_date_time(timeinfo);
    for (AppListPage *page : { &categories_page, &apps_page }) {
        page->bar_color = UI_COLOR_ACCENT;
        ui_label_set_text_fmt_if_changed(page->time, "%02d:%02d", timeinfo.tm_hour, timeinfo.tm_min);
    }
}

void app_list_scroll_to_top(void)
{
    if (!categories_page.root) return;
    if (drag.row) drag_drop();   /* The screen went off mid-drag */
    if (open_category) close_category();
    lv_obj_scroll_to_y(categories_page.scroll, 0, LV_ANIM_OFF);
}

#endif /* FACTORY_WATCH_UI */
