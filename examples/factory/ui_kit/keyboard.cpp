#include "keyboard.h"

#include "lifted_widget.h"
#include "widget_life.h"

#include <lvgl_private.h>       /* the field a keyboard types into, when that is gone */

/* Also for a pointer to a widget that is gone, which lv_obj_is_valid() would read with LVGL 9.6. */
static bool exists(lv_obj_t *widget)
{
    struct Search {
        lv_obj_t *widget;
        bool is_found;
    } search{ widget, false };
    lv_obj_tree_walk(nullptr, [](lv_obj_t *candidate, void *data) {
        Search &search = *static_cast<Search *>(data);
        if (candidate == search.widget) search.is_found = true;
        return search.is_found ? LV_OBJ_TREE_WALK_END : LV_OBJ_TREE_WALK_NEXT;
    }, &search);
    return search.is_found;
}

static lv_obj_t *&field_of(lv_obj_t *keyboard) { return reinterpret_cast<lv_keyboard_t *>(keyboard)->ta; }

/* LVGL keeps the pointer to a field that is gone, and types into it. So the keyboard and its field listen for the
 * deletion of each other, each with the other one as user data. */
static void field_deleted_cb(lv_event_t *e);
static void keyboard_deleted_cb(lv_event_t *e);

static void stop_listening(lv_obj_t *keyboard, lv_obj_t *field)
{
    lv_obj_remove_event_cb_with_user_data(keyboard, keyboard_deleted_cb, field);
    lv_obj_remove_event_cb_with_user_data(field, field_deleted_cb, keyboard);
}

static void field_deleted_cb(lv_event_t *e)
{
    lv_obj_t *keyboard = static_cast<lv_obj_t *>(lv_event_get_user_data(e)), *field = lv_event_get_target_obj(e);
    stop_listening(keyboard, field);
    if (field_of(keyboard) == field) field_of(keyboard) = nullptr;
}

static void keyboard_deleted_cb(lv_event_t *e)
{
    stop_listening(lv_event_get_target_obj(e), static_cast<lv_obj_t *>(lv_event_get_user_data(e)));
}

static void type_into(lv_obj_t *keyboard, lv_obj_t *textarea)
{
    lv_obj_t *&field = field_of(keyboard);
    if (!exists(field)) field = nullptr;            /* one that the app set with LVGL's own function */
    if (field) stop_listening(keyboard, field);
    lv_keyboard_set_textarea(keyboard, textarea);
    if (!textarea) return;
    lv_obj_add_event_cb(keyboard, keyboard_deleted_cb, LV_EVENT_DELETE, textarea);
    lv_obj_add_event_cb(textarea, field_deleted_cb, LV_EVENT_DELETE, keyboard);
}

void ui_soft_keyboard_restore(ui_soft_keyboard_lift_t *lift)
{
    if (!lift || !lift->lifted_obj) return;

    lv_obj_t *obj = lift->lifted_obj;
    lv_obj_t *parent = lift->original_parent;
    if (exists(obj) && exists(parent) && lv_obj_get_parent(obj) != parent && ui_put_back(obj)) {
        if (lift->original_index >= 0) {
            lv_obj_move_to_index(obj, lift->original_index);
        }
        lv_obj_set_width(obj, LV_PCT(100));
        lv_obj_update_layout(parent);
    }
    lift->lifted_obj = NULL;
    lift->original_parent = NULL;
    lift->original_index = -1;
}

void ui_soft_keyboard_show(lv_obj_t *keyboard, lv_obj_t *textarea,
                           lv_obj_t *lift_obj, ui_soft_keyboard_lift_t *lift)
{
    if (!ui_soft_keyboard_should_open() || !textarea || !exists(keyboard)) return;
    if (ui_is_being_deleted(keyboard) || ui_is_being_deleted(textarea)) return;

    ui_lift(keyboard);
    type_into(keyboard, textarea);
    lv_obj_set_size(keyboard, LV_PCT(100), LV_PCT(45));
    lv_obj_align(keyboard, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_remove_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
    lv_obj_update_layout(keyboard);

    if (lift && lift_obj) {
        if (lift->lifted_obj && lift->lifted_obj != lift_obj) {
            ui_soft_keyboard_restore(lift);
        }
        if (!lift->lifted_obj) {
            lift->lifted_obj = lift_obj;
            lift->original_parent = lv_obj_get_parent(lift_obj);
            lift->original_index = lv_obj_get_index(lift_obj);
        }
        ui_lift(lift_obj);
        lv_obj_set_width(lift_obj, LV_PCT(100));
        lv_obj_align(lift_obj, LV_ALIGN_BOTTOM_MID, 0, -lv_obj_get_height(keyboard));
        lv_obj_move_foreground(lift_obj);
    }
    lv_obj_move_foreground(keyboard);
}

void ui_soft_keyboard_hide(lv_obj_t *keyboard, ui_soft_keyboard_lift_t *lift)
{
    if (exists(keyboard)) {
        type_into(keyboard, NULL);
        lv_obj_add_flag(keyboard, LV_OBJ_FLAG_HIDDEN);
    }
    ui_soft_keyboard_restore(lift);
}
