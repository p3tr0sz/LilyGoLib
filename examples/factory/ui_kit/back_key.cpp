#include "back_key.h"

#include "board_input.h"
#include "click_soon.h"
#include "page_slide.h"
#include "widget_life.h"

#include <new>

static bool is_backspace_back()
{
    bool (*const asks)() = ui_board_input().is_backspace_back;
    return asks && asks();
}

static lv_indev_t *keyboard()
{
    lv_indev_t *input = lv_indev_get_next(nullptr);
    while (input && lv_indev_get_type(input) != LV_INDEV_TYPE_KEYPAD) input = lv_indev_get_next(input);
    return input;
}

/* An object passes a key on only when it says so. */
static void let_keys_up(lv_obj_t *from, lv_obj_t *to)
{
    lv_obj_tree_walk(from, [](lv_obj_t *object, void *top) {
        if (object != top) lv_obj_add_flag(object, LV_OBJ_FLAG_EVENT_BUBBLE);
        return LV_OBJ_TREE_WALK_NEXT;
    }, to);
}

namespace {

/* It lives in the events of its page: until that is deleted. */
class BackKey {
public:
    BackKey(lv_obj_t *page, lv_obj_t *button, lv_indev_t *keys) : page_(page), button_(button), keys_(keys) {}
    ~BackKey();
    BackKey(const BackKey &) = delete;
    BackKey &operator=(const BackKey &) = delete;

    void listen();

private:
    static void key_cb(lv_event_t *event);
    static void child_created_cb(lv_event_t *event);
    static void page_deleted_cb(lv_event_t *event);
    static void click_cb(void *back_key);
    void listen_on(lv_obj_t *object);
    void pressed(lv_event_t *event);

    /* A page may lie on another one: the last of them gives Backspace back. */
    static inline int s_count = 0;

    lv_obj_t *const page_, *const button_;
    lv_obj_t *const top_layer_ = lv_layer_top();
    lv_indev_t *const keys_;
    bool will_click_ = false;
};

void BackKey::click_cb(void *back_key)
{
    BackKey &back = *static_cast<BackKey *>(back_key);
    back.will_click_ = false;
    if (ui_exists(back.button_)) lv_obj_send_event(back.button_, LV_EVENT_CLICKED, back.keys_);
}

/* The click comes after the key: it may delete the page, and the widget that has the key. */
void BackKey::pressed(lv_event_t *event)
{
    if (lv_event_get_key(event) != LV_KEY_ESC || !is_backspace_back()) return;
    if (!ui_exists(button_) || ui_is_page_covered(page_)) return;
    lv_event_stop_processing(event);
    lv_indev_wait_release(keys_);
    if (!will_click_) will_click_ = lv_async_call(click_cb, this) == LV_RESULT_OK;
}

void BackKey::key_cb(lv_event_t *event) { static_cast<BackKey *>(lv_event_get_user_data(event))->pressed(event); }

void BackKey::child_created_cb(lv_event_t *event)
{
    lv_obj_t *const child = static_cast<lv_obj_t *>(lv_event_get_param(event));
    if (child) let_keys_up(child, lv_event_get_current_target_obj(event));
}

void BackKey::listen_on(lv_obj_t *object)
{
    lv_obj_add_event_cb(object, key_cb, LV_EVENT_KEY, this);
    lv_obj_add_event_cb(object, child_created_cb, LV_EVENT_CHILD_CREATED, this);
    let_keys_up(object, object);
}

void BackKey::listen()
{
    s_count++;
    lv_indev_set_key_remap_cb(keys_, [](lv_indev_t *, lv_key_t key) -> lv_key_t {
        return key == LV_KEY_BACKSPACE && is_backspace_back() ? LV_KEY_ESC : key;
    });
    listen_on(page_);
    lv_obj_add_event_cb(page_, page_deleted_cb, LV_EVENT_DELETE, this);
    if (top_layer_) listen_on(top_layer_);
}

BackKey::~BackKey()
{
    if (will_click_) lv_async_call_cancel(click_cb, this);
    if (--s_count == 0) lv_indev_set_key_remap_cb(keys_, nullptr);
    if (!top_layer_ || !ui_exists(top_layer_)) return;
    lv_obj_remove_event_cb_with_user_data(top_layer_, key_cb, this);
    lv_obj_remove_event_cb_with_user_data(top_layer_, child_created_cb, this);
}

void BackKey::page_deleted_cb(lv_event_t *event)
{
    BackKey *const back = static_cast<BackKey *>(lv_event_get_user_data(event));
    back->~BackKey();
    lv_free(back);
}

}   // namespace

void ui_add_back_key(lv_obj_t *page, lv_obj_t *back_button)
{
    if (!ui_board_input().is_backspace_back || !page || !back_button) return;
    lv_indev_t *const keys = keyboard();
    void *const memory = keys ? lv_malloc(sizeof(BackKey)) : nullptr;
    if (memory) (new (memory) BackKey(page, back_button, keys))->listen();
}

static void message_key_cb(lv_event_t *event)
{
    const uint32_t key = lv_event_get_key(event);
    if (!is_backspace_back() || (key != LV_KEY_BACKSPACE && key != LV_KEY_ESC)) return;
    lv_event_stop_bubbling(event);
    lv_event_stop_processing(event);
    if (lv_indev_t *const active = lv_indev_active()) lv_indev_wait_release(active);
    ui_click_soon(static_cast<lv_obj_t *>(lv_event_get_user_data(event)));
}

/* Before the button itself sees the key. */
void ui_add_message_back_key(lv_obj_t *box, lv_obj_t *back_button)
{
    if (!ui_board_input().is_backspace_back) return;
    lv_obj_t *const footer = lv_msgbox_get_footer(box);
    for (uint32_t i = 0; i < lv_obj_get_child_count(footer); i++) {
        lv_obj_add_event_cb(lv_obj_get_child(footer, i), message_key_cb,
                            static_cast<lv_event_code_t>(LV_EVENT_KEY | LV_EVENT_PREPROCESS), back_button);
    }
}
