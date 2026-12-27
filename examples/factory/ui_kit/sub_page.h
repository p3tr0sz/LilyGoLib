/**
 * @file  sub_page.h
 * @brief A page of an app over its first one: slides in, goes with a swipe or the back key, and with its owner.
 */
#pragma once

#include "parked_focus.h"
#include "try_build.h"

#include <lvgl.h>

#include <functional>
#include <memory>

/* A member of the screen that opens it, used again for each opening. UI thread only. What is on the page may point into
 * its owner: no widget of it is left when this object is gone. One case apart: when a `left` destroys it while LVGL
 * deletes the page above, the page stays, hidden, until LVGL works on its timers next. So leave the owner alone in
 * LV_EVENT_DELETE.
 *
 * `left` is where the owner stops what it started for the page, such as a timer. Each page for which build() was called
 * has it called once, at the moment the page begins to go and however it goes: back, close(), another open(), a build()
 * without memory, or a page below that goes. Those over that one hear it first, from the top down. All widgets are still
 * there then, but content() is nullptr. Nobody hears it once the app closes.
 *
 * `left` may open and close any page, and destroy any object, this one too. An object that is destroyed hears it of none
 * of its pages any more, not even of one below that is just going with the page of this `left`. The owners of other pages
 * that go still hear it.
 *
 * Declare a SubPage after everything that its widgets and its `left` use, best as the last member. It goes first then, and
 * while it goes the focus still moves: a field on its page may hear LV_EVENT_DEFOCUSED, one below LV_EVENT_FOCUSED.
 *
 * Of two SubPages in one object, declare the one that opens over the other after it:
 *     SubPage list_{ [this] { ... } };
 *     SubPage item_{ [this] { ... } };        // opens over list_, so it is destroyed first
 * The other way round, list_ goes first, and calls the `left` of item_ in an object that is half gone. The compiler does
 * not see that; the simulator writes a line to the log when it happens. Only when the whole app closes it does no harm,
 * as nobody hears `left` then. So an object that keeps a pointer to a widget of its page forgets it at LV_EVENT_DELETE,
 * not only in `left`.
 *
 * An encoder reaches rows made on a page below until this one closes, and could tap them: build them after that, or draw
 * the list again then.
 *
 * Open a page from the one on top only. Over a covered one it takes the encoder, though the person sees the other.
 *
 * open() and close() move the focus. A widget that hears LV_EVENT_DEFOCUSED may close pages then and destroy objects, but
 * not open a page: do that in lv_async_call(). */
class SubPage {
public:
    static constexpr size_t ROOM = 64 * 1024;       /* as the shell asks for the page of an app */

    SubPage() = default;
    explicit SubPage(std::function<void()> left);
    ~SubPage();
    SubPage(const SubPage &) = delete;
    SubPage &operator=(const SubPage &) = delete;

    /* Over the page that holds `from`, laid out like an app's; build(content) fills it. One that is still open is left
     * first. `room`: all that the page takes of LVGL's memory. Never throws, so it may be called in a callback of LVGL.
     * false: nothing is left of the new page. Without `room` the one that was open stays; it is gone when build() got no
     * memory. The person was told of either. Nobody is told when build() has closed the page or `left` has destroyed this
     * object, or when open() is called by a `left` or build() that an open() of the same object has called, or while the
     * object is destroyed: then it does nothing but write to the log. */
    bool open(lv_obj_t *from, const char *title, const UiBuild &build, size_t room = ROOM);

    /* Does nothing when no page is open. The page still slides away after it, and is drawn. */
    void close();

    lv_obj_t *content() const { return content_; }

private:
    struct Opening;
    struct Place;
    /* Shared, because `left` may destroy this object while it runs. */
    typedef std::shared_ptr<const std::function<void()>> Listener;

    static lv_obj_t *page_of(lv_obj_t *content) { return static_cast<lv_obj_t *>(lv_obj_get_user_data(content)); }
    static void back_cb(lv_event_t *event);
    static void page_gone_cb(lv_event_t *event);
    static void tell_owners(const lv_obj_t *page);
    static void tell(Listener left);

    void show(const Place &place, const char *title, const UiBuild &build, const Opening &opening);
    void slide_away();
    void end();
    std::unique_ptr<ParkedFocus> goes();
    void page_gone(lv_obj_t *page);
    void discard(lv_obj_t *page);
    void trace_wrong_order() const;

    static SubPage *s_open;             /* the one opened last, which has the focus; next_ is the one before it */
    static SubPage *s_waiting;          /* the next to hear `left`; next_ is the one after it */

    Listener left_;
    std::unique_ptr<ParkedFocus> focus_;        /* of what had it when this page came */
    lv_obj_t *content_ = nullptr;
    lv_obj_t *leaving_ = nullptr;       /* the last page, until it is deleted */
    lv_obj_t *untold_ = nullptr;        /* the page `left` is still to be called for, while this one waits */
    Opening *opening_ = nullptr;        /* while open() or the destructor runs */
    SubPage *next_ = nullptr;
};
