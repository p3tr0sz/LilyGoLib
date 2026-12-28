#include "title_bar_hiding.h"

#include "title_bar.h"
#include "widget_life.h"

#include <initializer_list>
#include <new>

static constexpr int32_t TOP_EDGE_PX = 28;

namespace {

/* It lives in the events of its page, until that is deleted. */
class HidingBar {
public:
    HidingBar(lv_obj_t *page, lv_obj_t *content) : page_(page), content_(content), bar_(lv_obj_get_child(page, 0)), line_(lv_obj_get_child(page, 1)) {}
    ~HidingBar();
    HidingBar(const HidingBar &) = delete;
    HidingBar &operator=(const HidingBar &) = delete;

    static HidingBar *of(lv_obj_t *page);
    bool start(uint32_t timeout_ms);            /* false: no memory for its timer */
    void go_on(uint32_t timeout_ms);
    void stop();

private:
    static void page_deleted_cb(lv_event_t *event);
    static void child_created_cb(lv_event_t *event);
    static void activity_cb(lv_event_t *event);
    void listen();
    bool is_whole() const { return ui_exists(content_) && ui_exists(bar_) && ui_exists(line_); }
    void set_hidden(bool hides);

    lv_obj_t *const page_, *const content_, *const bar_, *const line_;
    lv_timer_t *timer_ = nullptr;
    bool is_hidden_ = false;
};

/* The events of the content's children come here only when each of them passes them on. */
void pass_events_up(lv_obj_t *from, lv_obj_t *content)
{
    lv_obj_tree_walk(from, [](lv_obj_t *object, void *top) {
        if (object != top) lv_obj_add_flag(object, LV_OBJ_FLAG_EVENT_BUBBLE);
        return LV_OBJ_TREE_WALK_NEXT;
    }, content);
}

void HidingBar::set_hidden(bool hides)
{
    if (is_hidden_ == hides || !is_whole()) return;
    is_hidden_ = hides;
    lv_obj_set_flag(bar_, LV_OBJ_FLAG_HIDDEN, hides);
    lv_obj_set_flag(line_, LV_OBJ_FLAG_HIDDEN, hides);
    const int32_t top = hides ? 0 : ui_title_bar_height();
    lv_obj_set_height(content_, lv_display_get_vertical_resolution(nullptr) - top);
    lv_obj_align(content_, LV_ALIGN_TOP_MID, 0, top);
}

/* Whether this brings a hidden bar back. */
bool asks_for_the_bar(lv_event_t *event)
{
    const lv_event_code_t code = lv_event_get_code(event);
    if (code == LV_EVENT_KEY) return true;
    lv_indev_t *const finger = lv_event_get_indev(event);
    if (!finger) return false;
    if (code == LV_EVENT_GESTURE) return lv_indev_get_gesture_dir(finger) == LV_DIR_TOP;
    if (code != LV_EVENT_PRESSED) return false;
    lv_point_t point;
    lv_indev_get_point(finger, &point);
    return point.y <= TOP_EDGE_PX;
}

void HidingBar::activity_cb(lv_event_t *event)
{
    HidingBar &hiding = *static_cast<HidingBar *>(lv_event_get_user_data(event));
    if (hiding.is_hidden_ && !asks_for_the_bar(event)) return;
    hiding.set_hidden(false);
    lv_timer_reset(hiding.timer_);
}

void HidingBar::child_created_cb(lv_event_t *event)
{
    lv_obj_t *const child = static_cast<lv_obj_t *>(lv_event_get_param(event));
    if (child) pass_events_up(child, static_cast<HidingBar *>(lv_event_get_user_data(event))->content_);
}

bool HidingBar::start(uint32_t timeout_ms)
{
    timer_ = lv_timer_create([](lv_timer_t *timer) {
        HidingBar &hiding = *static_cast<HidingBar *>(lv_timer_get_user_data(timer));
        if (hiding.is_whole()) hiding.set_hidden(true);
        else lv_timer_pause(timer);
    }, timeout_ms, this);
    if (timer_) listen();
    return timer_ != nullptr;
}

void HidingBar::listen()
{
    lv_obj_add_event_cb(page_, page_deleted_cb, LV_EVENT_DELETE, this);
    lv_obj_add_event_cb(content_, child_created_cb, LV_EVENT_CHILD_CREATED, this);
    for (const lv_event_code_t code : { LV_EVENT_PRESSED, LV_EVENT_SCROLL, LV_EVENT_GESTURE, LV_EVENT_KEY }) {
        lv_obj_add_event_cb(content_, activity_cb, code, this);
    }
    pass_events_up(content_, content_);
}

void HidingBar::go_on(uint32_t timeout_ms)
{
    lv_timer_set_period(timer_, timeout_ms);
    lv_timer_reset(timer_);
    lv_timer_resume(timer_);
}

void HidingBar::stop()
{
    set_hidden(false);
    lv_timer_pause(timer_);
}

/* The content goes after its page, and may still report something then. */
HidingBar::~HidingBar()
{
    if (timer_) lv_timer_delete(timer_);
    if (ui_exists(content_)) lv_obj_remove_event_cb_with_user_data(content_, nullptr, this);
}

void HidingBar::page_deleted_cb(lv_event_t *event)
{
    HidingBar *const hiding = static_cast<HidingBar *>(lv_event_get_user_data(event));
    hiding->~HidingBar();
    lv_free(hiding);
}

HidingBar *HidingBar::of(lv_obj_t *page)
{
    for (uint32_t i = 0; page && i < lv_obj_get_event_count(page); i++) {
        lv_event_dsc_t *const listener = lv_obj_get_event_dsc(page, i);
        if (listener && lv_event_dsc_get_cb(listener) == page_deleted_cb) return static_cast<HidingBar *>(lv_event_dsc_get_user_data(listener));
    }
    return nullptr;
}

/* nullptr once its deletion has begun: the HidingBar goes first, and LVGL still calls back from the content after that. */
lv_obj_t *page_of(lv_obj_t *content)
{
    lv_obj_t *const page = content ? static_cast<lv_obj_t *>(lv_obj_get_user_data(content)) : nullptr;
    return ui_is_being_deleted(page) ? nullptr : page;
}

}   // namespace

void ui_app_page_enable_nav_auto_hide(lv_obj_t *content, uint32_t timeout_ms)
{
    lv_obj_t *const page = page_of(content);
    if (!page || lv_obj_get_child_count(page) < 3) return;
    if (HidingBar *const hiding = HidingBar::of(page)) {
        hiding->go_on(timeout_ms);
        return;
    }
    void *const memory = lv_malloc(sizeof(HidingBar));
    if (!memory) return;
    HidingBar *const hiding = new (memory) HidingBar(page, content);
    if (hiding->start(timeout_ms)) return;
    hiding->~HidingBar();
    lv_free(hiding);
}

void ui_app_page_disable_nav_auto_hide(lv_obj_t *content)
{
    if (HidingBar *const hiding = HidingBar::of(page_of(content))) hiding->stop();
}
