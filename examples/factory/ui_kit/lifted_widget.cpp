#include "lifted_widget.h"

#include "widget_life.h"

#include <lvgl.h>
#include <new>

/* Both widgets are listened to with this, so whichever is deleted first, the other one is not left with a pointer
 * to it. */
struct LiftedWidget {
    lv_obj_t *widget;
    lv_obj_t *home;         /* the parent it was lifted from */
};

static void widget_deleted_cb(lv_event_t *e);
static void home_deleted_cb(lv_event_t *e);

static void forget(LiftedWidget *lifted)
{
    lv_obj_remove_event_cb_with_user_data(lifted->widget, widget_deleted_cb, lifted);
    lv_obj_remove_event_cb_with_user_data(lifted->home, home_deleted_cb, lifted);
    lv_free(lifted);
}

static void widget_deleted_cb(lv_event_t *e) { forget(static_cast<LiftedWidget *>(lv_event_get_user_data(e))); }

static void home_deleted_cb(lv_event_t *e)
{
    LiftedWidget *lifted = static_cast<LiftedWidget *>(lv_event_get_user_data(e));
    lv_obj_t *widget = lifted->widget;
    forget(lifted);
    lv_obj_delete(widget);
}

/* The newest first: LVGL keeps a callback that was just removed until the event it was removed in is over. */
static LiftedWidget *lifted_of(lv_obj_t *widget)
{
    if (lv_obj_get_parent(widget) != lv_layer_top()) return nullptr;
    for (uint32_t i = lv_obj_get_event_count(widget); i > 0; i--) {
        lv_event_dsc_t *callback = lv_obj_get_event_dsc(widget, i - 1);
        if (lv_event_dsc_get_cb(callback) != widget_deleted_cb) continue;
        return static_cast<LiftedWidget *>(lv_event_dsc_get_user_data(callback));
    }
    return nullptr;
}

void ui_lift(lv_obj_t *widget)
{
    lv_obj_t *home = lv_obj_get_parent(widget);
    if (home == lv_layer_top() || ui_is_being_deleted(widget)) return;
    void *memory = lv_malloc(sizeof(LiftedWidget));
    if (!memory) return;
    LiftedWidget *lifted = new (memory) LiftedWidget{ widget, home };
    lv_obj_add_event_cb(widget, widget_deleted_cb, LV_EVENT_DELETE, lifted);
    lv_obj_add_event_cb(home, home_deleted_cb, LV_EVENT_DELETE, lifted);
    lv_obj_set_parent(widget, lv_layer_top());
}

bool ui_is_lifted(lv_obj_t *widget) { return lifted_of(widget) != nullptr; }

bool ui_put_back(lv_obj_t *widget)
{
    LiftedWidget *lifted = lifted_of(widget);
    if (!lifted) return false;
    lv_obj_set_parent(widget, lifted->home);
    forget(lifted);
    return true;
}
