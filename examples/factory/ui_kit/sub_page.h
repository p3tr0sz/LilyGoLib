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
 * its owner: no widget of it is left when this object is gone. */
class SubPage {
public:
    static constexpr size_t ROOM = 64 * 1024;       /* as the shell asks for the page of an app */

    SubPage() = default;
    /* left: called once for each page, when the person or close() has left it, but not when open() returned false and
     * never once the app is closing. The page still slides away then. It may open another one. */
    explicit SubPage(std::function<void()> left);
    ~SubPage();
    SubPage(const SubPage &) = delete;
    SubPage &operator=(const SubPage &) = delete;

    /* Over the page that holds `from`, laid out like an app's; build(content) fills it. One that is still open is left
     * first. false: there was no memory; nothing is left of the page and the person was told. Never throws, so it may be
     * called in a callback of LVGL. `room`: all that the page takes of LVGL's memory. */
    bool open(lv_obj_t *from, const char *title, const UiBuild &build, size_t room = ROOM);

    /* Does nothing when no page is open. */
    void close();

    /* nullptr from the moment the page begins to slide away, before `left` is called. */
    lv_obj_t *content() const { return content_; }

private:
    static void back_cb(lv_event_t *event);
    static void page_gone_cb(lv_event_t *event);
    lv_obj_t *make_way(lv_obj_t *from);
    void show(lv_obj_t *below, const char *title, const UiBuild &build);
    void slide_away();
    void page_gone(lv_obj_t *page);

    /* Shared, because `left` may destroy this object while it runs. */
    typedef std::shared_ptr<const std::function<void()>> Listener;
    static void tell(Listener left);

    Listener left_;
    ParkedFocus focus_;
    lv_obj_t *content_ = nullptr;
    lv_obj_t *leaving_ = nullptr;       /* the last page, while it slides away */
};
