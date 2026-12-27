#include "page_slide.h"

#include "page.h"
#include "widget_life.h"

static constexpr uint32_t IN_MS = 200, OUT_MS = 180;
static constexpr lv_obj_flag_t LEAVING = LV_OBJ_FLAG_USER_4, APP_CLOSING = LV_OBJ_FLAG_USER_3;       /* of a page */

static void set_x(void *page, int32_t x)
{
    lv_obj_set_x(static_cast<lv_obj_t *>(page), x);
}

struct Slide {
    int32_t from, to;
    uint32_t duration_ms, delay_ms;
    lv_anim_completed_cb_t completed;
};

static void slide(lv_obj_t *page, const Slide &how)
{
    lv_anim_delete(page, set_x);
    lv_anim_t animation;
    lv_anim_init(&animation);
    lv_anim_set_var(&animation, page);
    lv_anim_set_values(&animation, how.from, how.to);
    lv_anim_set_duration(&animation, how.duration_ms);
    lv_anim_set_delay(&animation, how.delay_ms);
    lv_anim_set_path_cb(&animation, lv_anim_path_ease_out);
    lv_anim_set_exec_cb(&animation, set_x);
    if (how.completed) lv_anim_set_completed_cb(&animation, how.completed);
    lv_anim_start(&animation);
}

/* Both kinds of page (page.h) are known by their content, whose user data is the page it is on. */
static bool is_page(lv_obj_t *object)
{
    for (uint32_t i = 0; i < lv_obj_get_child_count(object); i++) {
        if (lv_obj_get_user_data(lv_obj_get_child(object, i)) == object) return true;
    }
    return false;
}

lv_obj_t *ui_page_of(lv_obj_t *object)
{
    while (object && !is_page(object)) object = lv_obj_get_parent(object);
    return object;
}

/* The first child of the bar, which is the page's first child. A bare page has it elsewhere, but is never slid. */
lv_obj_t *ui_page_back_button(lv_obj_t *page)
{
    lv_obj_t *bar = lv_obj_get_child(page, 0);
    return bar ? lv_obj_get_child(bar, 0) : nullptr;
}

static lv_obj_t *page_below(lv_obj_t *page) { return ui_page_of(lv_obj_get_parent(page)); }

bool ui_is_page_leaving(lv_obj_t *page) { return lv_obj_has_flag(page, LEAVING); }
void ui_mark_page_leaving(lv_obj_t *page) { lv_obj_add_flag(page, LEAVING); }

void ui_mark_app_closing(lv_obj_t *page) { lv_obj_add_flag(page, APP_CLOSING); }

/* Asks every widget below: a page whose deletion has begun may have lost its content, by which it is known. */
bool ui_is_app_closing(lv_obj_t *page)
{
    while (page && !lv_obj_has_flag(page, APP_CLOSING)) page = lv_obj_get_parent(page);
    return page != nullptr;
}

lv_event_code_t ui_app_closing_event()
{
    static const lv_event_code_t code = static_cast<lv_event_code_t>(lv_event_register_id());
    return code;
}

lv_obj_t *ui_app_page_of(lv_obj_t *object)
{
    lv_obj_t *lowest = lv_obj_get_screen(object);
    for (lv_obj_t *page = ui_page_of(object); page; page = page_below(page)) lowest = page;
    return lowest;
}

bool ui_is_page_covered(lv_obj_t *page)
{
    for (uint32_t i = 0; i < lv_obj_get_child_count(page); i++) {
        lv_obj_t *child = lv_obj_get_child(page, i);
        if (is_page(child) && !ui_is_page_leaving(child)) return true;
    }
    return false;
}

/* What goes over a leaving page would be deleted with it. */
lv_obj_t *ui_page_to_cover(lv_obj_t *from)
{
    lv_obj_t *stays = ui_page_of(from);
    for (lv_obj_t *page = stays; page; page = page_below(page)) {
        if (ui_is_page_leaving(page) || ui_is_being_deleted(page)) stays = page_below(page);
    }
    return stays ? stays : lv_obj_get_screen(from);
}

lv_obj_t *ui_slide_page_in(lv_obj_t *from, const char *title, lv_event_cb_t back_cb)
{
    lv_obj_t *content = ui_create_app_page(ui_page_to_cover(from), title, back_cb);
    if (!content) return nullptr;
    lv_obj_t *page = static_cast<lv_obj_t *>(lv_obj_get_user_data(content));
    const int32_t width = lv_display_get_horizontal_resolution(nullptr);
    lv_obj_set_x(page, width);
    slide(page, { width, 0, IN_MS, 0, nullptr });
    /* No buzz: the slide shows it, and taps buzz sparingly (watch-ux-guidelines.md 8.2). */
    return content;
}

static void take_no_more_taps(lv_obj_t *page)
{
    lv_obj_t *cover = lv_obj_create(page);
    if (!cover) return;
    lv_obj_remove_style_all(cover);
    lv_obj_set_size(cover, LV_PCT(100), LV_PCT(100));
    lv_obj_update_layout(cover);        /* or it has no size before the next frame, and a tap gets through */
}

void ui_slide_page_out(lv_obj_t *page, uint32_t delay_ms)
{
    if (!page || ui_is_page_leaving(page)) return;
    ui_mark_page_leaving(page);
    lv_obj_add_state(ui_page_back_button(page), LV_STATE_DISABLED);     /* the back swipe leaves it alone then */
    take_no_more_taps(page);
    /* From its style x: the back swipe has just slid the page out, and the laid-out x is still a frame behind, where
     * the page would hop back to. */
    slide(page, { lv_obj_get_style_x(page, LV_PART_MAIN), lv_display_get_horizontal_resolution(nullptr), OUT_MS, delay_ms,
                  lv_obj_delete_anim_completed_cb });
}

static void go_back_cb(lv_event_t *event)
{
    ui_slide_page_out(ui_page_of(lv_event_get_target_obj(event)), 0);
}

lv_obj_t *ui_push_page(lv_obj_t *from, const char *title) { return ui_slide_page_in(from, title, go_back_cb); }

void ui_pop_page(lv_obj_t *content)
{
    if (content) ui_slide_page_out(static_cast<lv_obj_t *>(lv_obj_get_user_data(content)), 0);
}
