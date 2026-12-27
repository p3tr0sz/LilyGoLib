/* Which pages go when one goes, who gets the focus then, and in which order their owners hear it (sub_page.h). As in
 * sub_page.cpp, nothing uses an object any more after the app was called: it may be destroyed. */
#include "sub_page.h"

#include "core/lifecycle/lifecycle_log.h"
#include "page_slide.h"
#include "widget_life.h"

#include <utility>

SubPage *SubPage::s_open = nullptr;
SubPage *SubPage::s_waiting = nullptr;

static bool is_on(lv_obj_t *widget, lv_obj_t *page)
{
    while (widget && widget != page) widget = lv_obj_get_parent(widget);
    return widget != nullptr;
}

/* From now on neither the open page nor those over it are open, and their owners wait to hear it. The focus that was
 * parked for one of them is now for the page opened after it, or comes back from here when there is none. */
std::unique_ptr<ParkedFocus> SubPage::goes()
{
    lv_obj_t *const lowest = page_of(content_);
    const bool is_app_closing = ui_is_app_closing(lowest);
    std::unique_ptr<ParkedFocus> freed;
    SubPage *newer = nullptr;
    for (SubPage *at = s_open, *older; at; at = older) {
        older = at->next_;
        if (!is_on(at->content_, lowest)) {
            newer = at;
            continue;
        }
        (newer ? newer->focus_ : freed) = std::move(at->focus_);
        (newer ? newer->next_ : s_open) = older;
        at->next_ = nullptr;
        lv_obj_t *const last = std::exchange(at->leaving_, page_of(std::exchange(at->content_, nullptr)));
        if (last) lv_obj_delete(last);          /* still on its way from the last time */
        if (is_app_closing) continue;
        SubPage **end = &s_waiting;
        while (*end) end = &(*end)->next_;
        *end = at;
    }
    return freed;
}

void SubPage::page_gone_cb(lv_event_t *event)
{
    static_cast<SubPage *>(lv_event_get_user_data(event))->page_gone(lv_event_get_target_obj(event));
}

/* Its widgets are still there. It may not have been closed here: somebody else deleted it, or the page below. */
void SubPage::page_gone(lv_obj_t *page)
{
    std::unique_ptr<ParkedFocus> focus;
    if (content_ && page == page_of(content_)) focus = goes();
    if (page != leaving_) return;
    leaving_ = nullptr;
    if (focus && !ui_is_being_deleted(lv_obj_get_parent(page))) focus->give_back();
    if (is_waiting(this)) tell_who_waits();         /* else it may be goes() that deletes the page */
}

/* Only compares: the object may be gone. */
bool SubPage::is_waiting(const SubPage *page)
{
    const SubPage *at = s_waiting;
    while (at && at != page) at = at->next_;
    return at != nullptr;
}

void SubPage::tell_who_waits()
{
    while (SubPage *next = s_waiting) {
        s_waiting = std::exchange(next->next_, nullptr);
        tell(next->left_);
    }
}

/* Called from callbacks of LVGL, which no exception may cross. */
void SubPage::tell(Listener left)
{
    if (!left) return;
    try {
        (*left)();
    } catch (...) {
        ui_say_no_memory();
    }
}

/* Called for one that is being destroyed. The members of an object go right after each other, the last one first. So when
 * the next to go is the one that lay over this one, both are most likely in one object, in the wrong order. */
void SubPage::trace_wrong_order() const
{
#ifndef ARDUINO
    static constexpr uint32_t SAME_OBJECT_MS = 20;
    static const SubPage *s_over_the_last = nullptr;        /* only compared: it may be gone */
    static uint32_t s_last_went_ms = 0;
    if (s_over_the_last == this && lv_tick_elaps(s_last_went_ms) < SAME_OBJECT_MS) {
        lifecycle_log("SubPage: destroyed after the one it lay over; declare it after that one (ui_kit/sub_page.h)");
    }
    for (const SubPage *at = s_waiting; at; at = at->next_) {
        if (at->next_ != this) continue;
        s_over_the_last = at;
        s_last_went_ms = lv_tick_get();
    }
#endif
}
