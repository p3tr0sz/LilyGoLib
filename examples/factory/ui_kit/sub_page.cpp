#include "sub_page.h"

#include "core/memory/memory_room.h"
#include "made.h"
#include "page_slide.h"
#include "widget_life.h"

#include <string>
#include <utility>

/* While a SubPage goes with its owner, so do the pages that lie over its own. Nobody is told: it is all the same app. */
static bool s_owner_is_going = false;

static lv_obj_t *page_of(lv_obj_t *content) { return static_cast<lv_obj_t *>(lv_obj_get_user_data(content)); }

SubPage::SubPage(std::function<void()> left)
    : left_(std::make_shared<const std::function<void()>>(std::move(left))) {}

SubPage::~SubPage()
{
    const bool was_going = std::exchange(s_owner_is_going, true);
    if (leaving_) lv_obj_delete(leaving_);
    if (content_) lv_obj_delete(page_of(content_));
    s_owner_is_going = was_going;
}

bool SubPage::open(lv_obj_t *from, const char *title, const UiBuild &build, size_t room)
{
    if (memory_has_room_for(HeapToAsk::kPsram, room)) {
        try {
            const std::string kept_title = title;       /* `left` may delete the label it is from */
            lv_obj_t *below = make_way(from);
            show(below, kept_title.c_str(), build);
            return true;
        } catch (...) {
        }
    }
    ui_say_no_memory();
    return false;
}

/* Leaves the open page. Returns the one below, found before `left` is called, which may delete `from` too. */
lv_obj_t *SubPage::make_way(lv_obj_t *from)
{
    const bool was_open = content_ != nullptr;
    if (was_open) slide_away();
    lv_obj_t *below = ui_page_to_cover(from);
    if (was_open) tell(left_);
    if (content_) slide_away();         /* `left` has opened one, but this call is what the person asked for last */
    return below;
}

void SubPage::show(lv_obj_t *below, const char *title, const UiBuild &build)
{
    focus_.park();
    lv_obj_t *content = nullptr;
    try {
        content = content_ = ui_made(ui_slide_page_in(below, title, back_cb));
        lv_obj_set_user_data(ui_page_back_button(page_of(content)), this);
        lv_obj_add_event_cb(page_of(content), page_gone_cb, LV_EVENT_DELETE, this);
        build(content);
    } catch (...) {
        if (content_ == content) content_ = nullptr;            /* else build() has closed it */
        if (content) lv_obj_delete(page_of(content));
        if (!content_) focus_.give_back();
        throw;
    }
}

void SubPage::close()
{
    if (!content_) return;
    slide_away();
    tell(left_);
}

void SubPage::slide_away()
{
    if (leaving_) lv_obj_delete(leaving_);      /* still on its way from the last time */
    leaving_ = page_of(std::exchange(content_, nullptr));
    focus_.give_back();
    ui_slide_page_out(leaving_, 0);
}

/* An encoder's key may still click the button of a page that is leaving. */
void SubPage::back_cb(lv_event_t *event)
{
    lv_obj_t *button = lv_event_get_target_obj(event);
    SubPage *self = static_cast<SubPage *>(lv_obj_get_user_data(button));
    if (self && self->content_ && page_of(self->content_) == ui_page_of(button)) self->close();
}

/* The events of what is on a page may bubble up to it. */
void SubPage::page_gone_cb(lv_event_t *event)
{
    lv_obj_t *page = lv_event_get_target_obj(event);
    if (page == lv_event_get_current_target_obj(event)) static_cast<SubPage *>(lv_event_get_user_data(event))->page_gone(page);
}

/* Also when it was not closed here: the page below went, and this one with it. */
void SubPage::page_gone(lv_obj_t *page)
{
    if (page == leaving_) leaving_ = nullptr;
    if (!content_ || page != page_of(content_)) return;
    content_ = nullptr;
    if (!ui_is_being_deleted(lv_obj_get_parent(page))) focus_.give_back();
    if (!s_owner_is_going) tell(left_);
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
