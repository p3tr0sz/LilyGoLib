#include "back_swipe.h"

#include "board_input.h"
#include "feedback.h"
#include "follow_finger.h"
#include "long_press.h"
#include "page.h"
#include "screen_size.h"
#include "swipe_bubble.h"
#include "swipe_path.h"
#include "widget_life.h"

#include <new>
#include <optional>

static constexpr uint32_t LONGEST_MS = 1000;            /* not for a page that follows: a slow swipe goes back too */
static constexpr uint32_t LOOK_EVERY_MS = 16;
static constexpr int32_t TURNS_AWAY_AFTER_PX = 10;

namespace {

/* It lives in the events of its root: until that is deleted. */
class BackSwipe {
public:
    BackSwipe(lv_obj_t *root, lv_obj_t *target, lv_event_code_t event) : root_(root), target_(target), event_(event), page_(root) {}
    ~BackSwipe();
    BackSwipe(const BackSwipe &) = delete;
    BackSwipe &operator=(const BackSwipe &) = delete;

    /* An object may have more than one, for different targets. */
    template <typename Condition> static bool has_one(lv_obj_t *root, Condition condition);
    bool is_page_moving() const { return page_.is_following(); }

    static void root_deleted_cb(lv_event_t *event);
    static void finger_cb(lv_event_t *event);

private:
    void begin(lv_indev_t *finger, const SwipePath &path);
    SwipeProgress look(lv_indev_t *finger);
    void look_again();
    void cancel();
    void pressed(lv_indev_t *finger, lv_obj_t *touched);
    void released(lv_indev_t *finger, lv_obj_t *touched);
    void end_following(lv_indev_t *finger, const SwipeProgress &progress);
    void page_is_out();
    void turn_away(lv_indev_t *finger);
    void end_turning_away(lv_indev_t *finger);

    bool took_too_long() const { return path_->took_ms() > LONGEST_MS && !page_.is_following() && !is_turned_away_; }
    /* A page that follows is meant to leave the screen. */
    bool is_out_of_sight() const { return !lv_obj_is_visible(root_) && !page_.is_following(); }
    void stop_looking();

    lv_obj_t *const root_, *const target_;
    const lv_event_code_t event_;
    lv_indev_t *finger_ = nullptr;          /* the one that swipes now */
    std::optional<SwipePath> path_;         /* its last one */
    bool was_felt_ = false;
    bool is_turned_away_ = false;           /* on the watch it went to the left: this touch is no tap any more */
    lv_timer_t *timer_ = nullptr;
    bool *deleted_ = nullptr;               /* set when the root is deleted while its back event runs */
    FollowingPage page_;                    /* on the watch */
    SwipeBubble bubble_;                    /* elsewhere */
};

bool is_inside(lv_obj_t *root, lv_obj_t *object)
{
    for (; object; object = lv_obj_get_parent(object)) {
        if (object == root) return true;
    }
    return false;
}

void BackSwipe::stop_looking()
{
    if (timer_) lv_timer_delete(timer_);
    timer_ = nullptr;
}

/* Not a finger that scrolls: LVGL clicks nothing then as it is. */
void BackSwipe::turn_away(lv_indev_t *finger)
{
    if (is_turned_away_ || lv_indev_get_scroll_obj(finger)) return;
    is_turned_away_ = true;
    ui_hold_off_long_press(finger);
}

void BackSwipe::end_turning_away(lv_indev_t *finger)
{
    if (!is_turned_away_) return;
    is_turned_away_ = false;
    if (finger) ui_allow_long_press(finger);
}

/* Where the finger is now, and the page or the arrow with it. */
SwipeProgress BackSwipe::look(lv_indev_t *finger)
{
    lv_point_t point;
    lv_indev_get_point(finger, &point);
    const SwipeProgress progress = path_->progress_at(point);
    if (progress.goes_back && !was_felt_) {
        was_felt_ = true;
        ui_feedback(Feedback::Tap);
    }
    if (ui_is_small_screen()) bubble_.show(lv_indev_get_display(finger), point.y, progress);
    else {
        if (progress.outward >= TURNS_AWAY_AFTER_PX && progress.outward > progress.vertical * 2) turn_away(finger);
        page_.moved(finger, progress.inward, progress.vertical);
    }
    return progress;
}

void BackSwipe::cancel()
{
    lv_indev_t *const finger = finger_;
    finger_ = nullptr;
    stop_looking();
    bubble_.leave_cancelled();
    end_turning_away(finger);
    page_.slide_back(finger);
}

/* LVGL sends no release when the widget under the finger was disabled meanwhile, or the press dropped
 * (lv_indev_wait_release()), so a finger that is up ends the swipe too. */
void BackSwipe::look_again()
{
    if (!finger_) stop_looking();
    else if (took_too_long() || is_out_of_sight() || lv_indev_get_state(finger_) != LV_INDEV_STATE_PRESSED) cancel();
    else look(finger_);
}

void BackSwipe::begin(lv_indev_t *finger, const SwipePath &path)
{
    finger_ = finger;
    path_ = path;
    was_felt_ = false;
    if (ui_is_small_screen()) bubble_.prepare(lv_indev_get_display(finger), path.from());
    else page_.touched(finger);
    look(finger);
    /* An input device has no PRESSING event to go by. */
    timer_ = lv_timer_create([](lv_timer_t *timer) { static_cast<BackSwipe *>(lv_timer_get_user_data(timer))->look_again(); },
                             LOOK_EVERY_MS, this);
}

void BackSwipe::pressed(lv_indev_t *finger, lv_obj_t *touched)
{
    if (finger_) cancel();                  /* it never got its release: look_again() */
    if (!lv_obj_is_visible(root_) || ui_swipe_back_root(touched) != root_) return;
    if (page_.is_sliding_out()) return;     /* it is owed its back: the slide goes on */
    if (const std::optional<SwipePath> path = SwipePath::begin(finger, root_, touched)) begin(finger, *path);
}

void BackSwipe::released(lv_indev_t *finger, lv_obj_t *touched)
{
    if (finger_ != finger) return;
    if (took_too_long() || is_out_of_sight() || !is_inside(root_, touched) || !ui_exists(target_)
        || lv_obj_has_state(target_, LV_STATE_DISABLED)) {
        cancel();
        return;
    }
    const SwipeProgress progress = look(finger);
    finger_ = nullptr;
    stop_looking();
    if (progress.goes_back) bubble_.leave_accepted();
    else bubble_.leave_cancelled();
    const bool was_turned_away = is_turned_away_;
    end_turning_away(finger);
    if (page_.is_following()) {
        end_following(finger, progress);
        return;
    }
    if (was_turned_away) lv_indev_reset(finger, nullptr);       /* clicks nothing */
    if (!progress.goes_back) return;
    /* Going back may delete the page, and with it this. The release must not click a widget, so the reset comes first. */
    lv_obj_t *const target = target_;
    const lv_event_code_t back = event_;
    lv_indev_reset(finger, nullptr);
    lv_obj_send_event(target, back, finger);
}

/* Either way this release clicks nothing. */
void BackSwipe::end_following(lv_indev_t *finger, const SwipeProgress &progress)
{
    lv_indev_reset(finger, nullptr);
    if (progress.goes_back) page_.slide_out(finger, [](void *swipe) { static_cast<BackSwipe *>(swipe)->page_is_out(); }, this);
    else page_.slide_back(finger);
}

/* Going back does not always close the page: an app may show its previous screen on it (the chat of the LoRa Hub) or not
 * want to leave now (USB Disk while the computer has the card). A page that is still there comes back, as no swipe reaches
 * it outside the screen. */
void BackSwipe::page_is_out()
{
    if (ui_exists(target_)) {
        bool is_deleted = false;
        deleted_ = &is_deleted;
        lv_obj_send_event(target_, event_, nullptr);
        if (is_deleted) return;             /* as usual, and this with it */
        deleted_ = nullptr;
    }
    page_.put_back();
}

void BackSwipe::finger_cb(lv_event_t *event)
{
    BackSwipe &swipe = *static_cast<BackSwipe *>(lv_event_get_user_data(event));
    lv_indev_t *const finger = static_cast<lv_indev_t *>(lv_event_get_target(event));
    lv_obj_t *const touched = static_cast<lv_obj_t *>(lv_event_get_param(event));
    switch (lv_event_get_code(event)) {
        case LV_EVENT_PRESSED: swipe.pressed(finger, touched); break;
        case LV_EVENT_RELEASED: swipe.released(finger, touched); break;
        case LV_EVENT_DELETE:
        case LV_EVENT_INDEV_RESET:
        case LV_EVENT_LONG_PRESSED:
            if (swipe.finger_ == finger) swipe.cancel();
            break;
        default: break;
    }
}

/* LVGL resets the finger only after this event, which would no longer reach the swipe. */
BackSwipe::~BackSwipe()
{
    for (lv_indev_t *input = lv_indev_get_next(nullptr); input; input = lv_indev_get_next(input)) {
        lv_indev_remove_event_cb_with_user_data(input, finger_cb, this);
    }
    stop_looking();
    end_turning_away(finger_);
    page_.stop(finger_);
    if (deleted_) *deleted_ = true;
}

void BackSwipe::root_deleted_cb(lv_event_t *event)
{
    BackSwipe *const swipe = static_cast<BackSwipe *>(lv_event_get_user_data(event));
    swipe->~BackSwipe();
    lv_free(swipe);
}

template <typename Condition> bool BackSwipe::has_one(lv_obj_t *root, Condition condition)
{
    for (uint32_t i = 0; i < lv_obj_get_event_count(root); i++) {
        lv_event_dsc_t *const listener = lv_obj_get_event_dsc(root, i);
        if (!listener || lv_event_dsc_get_cb(listener) != root_deleted_cb) continue;
        if (condition(*static_cast<const BackSwipe *>(lv_event_dsc_get_user_data(listener)))) return true;
    }
    return false;
}

}   // namespace

/* The events of the finger itself, as a scrolling child does not pass its own on. */
void ui_enable_edge_swipe_back(lv_obj_t *root, lv_obj_t *back_target, lv_event_code_t back_event)
{
    if (!ui_board_input().has_touch || !root || !back_target) return;
    void *const memory = lv_malloc(sizeof(BackSwipe));
    if (!memory) return;
    BackSwipe *const swipe = new (memory) BackSwipe(root, back_target, back_event);
    lv_obj_add_event_cb(root, BackSwipe::root_deleted_cb, LV_EVENT_DELETE, swipe);
    for (lv_indev_t *input = lv_indev_get_next(nullptr); input; input = lv_indev_get_next(input)) {
        if (lv_indev_get_type(input) == LV_INDEV_TYPE_POINTER) lv_indev_add_event_cb(input, BackSwipe::finger_cb, LV_EVENT_ALL, swipe);
    }
}

lv_obj_t *ui_swipe_back_root(lv_obj_t *object)
{
    for (; object; object = lv_obj_get_parent(object)) {
        if (BackSwipe::has_one(object, [](const BackSwipe &) { return true; })) return object;
    }
    return nullptr;
}

bool ui_swipe_back_is_moving(lv_obj_t *object)
{
    lv_obj_t *const root = ui_swipe_back_root(object);
    return root && BackSwipe::has_one(root, [](const BackSwipe &swipe) { return swipe.is_page_moving(); });
}
