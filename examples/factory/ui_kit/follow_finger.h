/**
 * @file  follow_finger.h
 * @brief A page of the watch that moves with the finger in a back swipe, and slides out or back into place when it is let go.
 */
#pragma once

#include <lvgl.h>

class FollowingPage {
public:
    explicit FollowingPage(lv_obj_t *page) : page_(page) {}
    ~FollowingPage() { lv_async_call_cancel(say_is_out, this); }
    FollowingPage(const FollowingPage &) = delete;
    FollowingPage &operator=(const FollowingPage &) = delete;

    /* A finger came down. A page that slides back into place is caught: it follows from where it is. */
    void touched(lv_indev_t *finger);
    /* So far inward and up or down from where the finger came down. The page follows once that is clearly sideways. */
    void moved(lv_indev_t *finger, int32_t inward, int32_t vertical);
    /* The two ends of following. finger: may be nullptr. */
    void slide_back(lv_indev_t *finger);
    void slide_out(lv_indev_t *finger, void (*is_out)(void *), void *user_data);
    /* The page is being deleted: no slide any more. */
    void stop(lv_indev_t *finger);

    bool is_following() const { return is_following_; }
    /* Between slide_out() and its is_out(). */
    bool is_sliding_out() const;
    /* To where it rests, unless something moves it. */
    void put_back();

private:
    void follow(lv_indev_t *finger);
    static void say_is_out(void *following);
    lv_anim_t slide_to(lv_indev_t *finger, int32_t x);

    lv_obj_t *const page_;
    int32_t rests_at_ = 0;          /* its x before it began to follow */
    int32_t caught_at_ = 0;         /* so far from there the finger caught it, else 0 */
    bool is_following_ = false;
    bool did_parent_scroll_ = false;
    bool is_out_untold_ = false;    /* the slide has ended, is_out() comes next */
    void (*is_out_)(void *) = nullptr;
    void *user_data_ = nullptr;
};
