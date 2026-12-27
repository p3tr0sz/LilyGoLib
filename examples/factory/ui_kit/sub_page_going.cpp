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

/* From now on neither the open page nor those over it are open, and their owners wait to hear it. It is marked as leaving
 * or being deleted already. The focus that was parked for one of them is now for the page opened after it, or comes back
 * from here when there is none. */
std::unique_ptr<ParkedFocus> SubPage::goes()
{
    lv_obj_t *const lowest = page_of(content_);
    std::unique_ptr<ParkedFocus> freed;
    SubPage *newer = nullptr;
    for (SubPage *at = s_open, *older; at; at = older) {
        older = at->next_;
        if (!is_on(at->content_, lowest)) {
            newer = at;
            continue;
        }
        std::unique_ptr<ParkedFocus> &above = newer ? newer->focus_ : freed;
        if (above) at->focus_->take_those_that_stay(*above);
        above = std::move(at->focus_);
        (newer ? newer->next_ : s_open) = older;
        at->next_ = nullptr;
        lv_obj_t *const last = std::exchange(at->leaving_, page_of(std::exchange(at->content_, nullptr)));
        if (last) at->discard(last);            /* still on its way from the last time */
        SubPage **end = &s_waiting;
        while (*end) end = &(*end)->next_;
        *end = at;
    }
    return freed;
}

/* All have heard of this page of ours. A `left` may run while LVGL deletes a page that lies over it. */
void SubPage::discard(lv_obj_t *page)
{
    lv_obj_remove_event_cb_with_user_data(page, page_gone_cb, this);
    lv_obj_set_user_data(ui_page_back_button(page), nullptr);
    ui_delete_when_possible(page);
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
    if (focus) focus->give_back();
    tell_owners(this, page);
}

/* From the top down: the owners of the pages over `page`, then that of `lowest`, whose page it is. Both are only compared,
 * as the first to hear it may destroy them. Others may be waiting too, when this is called in a `left`: that is for the
 * call that made their pages go, and their owners may just be half gone. */
void SubPage::tell_owners(const SubPage *lowest, lv_obj_t *page)
{
    for (SubPage **at = &s_waiting; SubPage *const next = *at;) {
        if (next != lowest && !is_on(next->leaving_, page)) {
            at = &next->next_;
            continue;
        }
        *at = std::exchange(next->next_, nullptr);
        /* Without a page of its own it is `lowest`, whose page is just being deleted. */
        if (!ui_is_app_closing(next->leaving_ ? next->leaving_ : page)) tell(next->left_);
        at = &s_waiting;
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
    if (!leaving_ || ui_is_app_closing(leaving_)) return;
    for (const SubPage *at = s_waiting; at; at = at->next_) {
        if (at == this || !is_on(at->leaving_, leaving_)) continue;
        s_over_the_last = at;           /* the last one lies directly over it */
        s_last_went_ms = lv_tick_get();
    }
#endif
}
