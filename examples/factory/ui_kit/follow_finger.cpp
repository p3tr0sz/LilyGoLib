#include "follow_finger.h"

#include "long_press.h"
#include "page_move.h"

static constexpr int32_t BEGINS_AFTER_PX = 10;
static constexpr uint32_t SLIDE_MS = 160;

static void set_x_cb(void *page, int32_t x) { lv_obj_set_x(static_cast<lv_obj_t *>(page), x); }

static void tell_parent(lv_obj_t *page, lv_event_code_t event)
{
    if (lv_obj_t *const parent = lv_obj_get_parent(page)) lv_obj_send_event(parent, event, page);
}

/* As lv_obj_set_x() counts it. lv_obj_get_x() tells where the last layout put the page, a frame behind while it slides. */
static int32_t x_of(lv_obj_t *page) { return lv_obj_get_style_x(page, LV_PART_MAIN); }

void FollowingPage::follow(lv_indev_t *finger)
{
    is_following_ = true;
    /* A page past the edge makes its parent scrollable sideways, and the same drag would scroll it too. */
    lv_obj_t *const parent = lv_obj_get_parent(page_);
    did_parent_scroll_ = parent && lv_obj_has_flag(parent, LV_OBJ_FLAG_SCROLLABLE);
    if (did_parent_scroll_) lv_obj_remove_flag(parent, LV_OBJ_FLAG_SCROLLABLE);
    ui_hold_off_long_press(finger);
    tell_parent(page_, ui_page_leaves_place_event());
}

/* Gives back what follow() took. */
void FollowingPage::stop(lv_indev_t *finger)
{
    if (!is_following_) return;
    is_following_ = false;
    lv_obj_t *const parent = lv_obj_get_parent(page_);
    if (parent && did_parent_scroll_) lv_obj_add_flag(parent, LV_OBJ_FLAG_SCROLLABLE);
    if (finger) ui_allow_long_press(finger);
}

void FollowingPage::touched(lv_indev_t *finger)
{
    caught_at_ = 0;
    if (!lv_anim_delete(page_, set_x_cb)) return;
    caught_at_ = x_of(page_) - rests_at_;
    follow(finger);
}

/* Not while its owner slides it in or out (ui_push_page(), the app list, the shade): where it is then is not where it rests.
 * The swipe still counts. */
void FollowingPage::moved(lv_indev_t *finger, int32_t inward, int32_t vertical)
{
    if (!is_following_ && inward >= BEGINS_AFTER_PX && inward > vertical * 2 && !lv_anim_get(page_, nullptr)) {
        rests_at_ = x_of(page_);
        follow(finger);
    }
    if (is_following_) lv_obj_set_x(page_, rests_at_ + caught_at_ + inward);
}

/* Not started yet. */
lv_anim_t FollowingPage::slide_to(lv_indev_t *finger, int32_t x)
{
    if (lv_obj_t *const parent = lv_obj_get_parent(page_)) lv_obj_scroll_to_x(parent, 0, LV_ANIM_OFF);
    stop(finger);
    lv_anim_t slide;
    lv_anim_init(&slide);
    lv_anim_set_var(&slide, page_);
    lv_anim_set_values(&slide, x_of(page_), x);
    lv_anim_set_duration(&slide, SLIDE_MS);
    lv_anim_set_path_cb(&slide, lv_anim_path_ease_out);
    lv_anim_set_exec_cb(&slide, set_x_cb);
    return slide;
}

void FollowingPage::slide_back(lv_indev_t *finger)
{
    if (!is_following_) return;
    lv_anim_t slide = slide_to(finger, rests_at_);
    lv_anim_set_completed_cb(&slide, [](lv_anim_t *done) {
        tell_parent(static_cast<lv_obj_t *>(done->var), ui_page_is_in_place_event());
    });
    lv_anim_start(&slide);
}

void FollowingPage::say_is_out(void *following)
{
    FollowingPage &page = *static_cast<FollowingPage *>(following);
    page.is_out_untold_ = false;
    page.is_out_(page.user_data_);      /* may delete the page, and this with it */
}

/* is_out() comes after the animation and not from it: an app that closes may draw the screen at once (lv_refr_now()), which
 * runs all animations, and LVGL, still in the one that has ended, would go on from its freed memory. */
void FollowingPage::slide_out(lv_indev_t *finger, void (*is_out)(void *), void *user_data)
{
    if (!is_following_) return;
    is_out_ = is_out;
    user_data_ = user_data;
    lv_anim_t slide = slide_to(finger, lv_display_get_horizontal_resolution(nullptr));
    lv_anim_set_user_data(&slide, this);
    lv_anim_set_completed_cb(&slide, [](lv_anim_t *done) {
        FollowingPage &page = *static_cast<FollowingPage *>(lv_anim_get_user_data(done));
        page.is_out_untold_ = true;
        if (lv_async_call(say_is_out, &page) != LV_RESULT_OK) say_is_out(&page);
    });
    lv_anim_start(&slide);
}

/* The slide back into place has no user data. */
bool FollowingPage::is_sliding_out() const
{
    if (is_out_untold_) return true;
    lv_anim_t *const slide = lv_anim_get(page_, set_x_cb);
    return slide && lv_anim_get_user_data(slide) == this;
}

void FollowingPage::put_back()
{
    if (lv_anim_get(page_, nullptr)) return;
    lv_obj_set_x(page_, rests_at_);
    tell_parent(page_, ui_page_is_in_place_event());
}
