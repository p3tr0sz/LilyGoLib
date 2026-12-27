/* Whatever may call the app comes last in each function here, or is followed by a look whether this object is still there:
 * the app may destroy it. That is `left`, build(), and giving or taking the focus. */
#include "sub_page.h"

#include "core/lifecycle/lifecycle_log.h"
#include "core/memory/memory_room.h"
#include "made.h"
#include "page_slide.h"
#include "widget_life.h"

#include <string>
#include <utility>
#include <vector>

/* On the stack of open() and of the destructor: until it is gone, open() is refused. */
struct SubPage::Opening {
    explicit Opening(SubPage &opened) : page(&opened) { opened.opening_ = this; }
    ~Opening() { if (page) page->opening_ = nullptr; }
    bool is_gone() const { return !page; }

    SubPage *page;          /* nullptr: destroyed meanwhile */
};

/* What a page is opened from, and all that is on: the app may delete some of it before the page comes. */
struct SubPage::Place {
    explicit Place(lv_obj_t *from)
    {
        for (; from; from = lv_obj_get_parent(from)) widgets.push_back(from);
    }
    lv_obj_t *nearest() const
    {
        for (lv_obj_t *widget : widgets) {
            if (ui_exists(widget)) return widget;
        }
        return lv_screen_active();
    }

    std::vector<lv_obj_t *> widgets;
};

SubPage::SubPage(std::function<void()> left)
    : left_(std::make_shared<const std::function<void()>>(std::move(left))) {}

SubPage::~SubPage()
{
    if (opening_) opening_->page = nullptr;
    const Opening none(*this);
    left_.reset();
    end();
    trace_wrong_order();
    tell_owners(this, leaving_);        /* and this one waits no more, even if its page has gone already */
    if (leaving_) discard(leaving_);
}

bool SubPage::open(lv_obj_t *from, const char *title, const UiBuild &build, size_t room)
{
    if (opening_) {
        lifecycle_log("SubPage: open() refused, called while the same SubPage opens a page or is destroyed");
        return false;
    }
    const Opening opening(*this);
    if (memory_has_room_for(HeapToAsk::kPsram, room)) {
        try {
            const std::string kept_title = title;       /* `left` may delete the label it is from, and `from` */
            const Place place(from);
            lv_obj_t *const last = content_ ? page_of(content_) : leaving_;
            if (content_) slide_away();
            tell_owners(this, last);
            if (!opening.is_gone()) show(place, kept_title.c_str(), build, opening);
            return !opening.is_gone();
        } catch (...) {
        }
    }
    ui_say_no_memory();
    return false;
}

void SubPage::show(const Place &place, const char *title, const UiBuild &build, const Opening &opening)
{
    auto focus = std::make_unique<ParkedFocus>();
    focus->park();
    if (opening.is_gone()) return focus->give_back();
    lv_obj_t *const content = ui_slide_page_in(place.nearest(), title, back_cb);
    if (!content) {
        focus->give_back();
        throw std::bad_alloc();
    }
    lv_obj_t *const page = page_of(content);
    content_ = content;
    focus_ = std::move(focus);
    next_ = std::exchange(s_open, this);
    lv_obj_set_user_data(ui_page_back_button(page), this);
    lv_obj_add_event_cb(page, page_gone_cb, LV_EVENT_DELETE, this);
    try {
        build(content);
    } catch (...) {
        if (!opening.is_gone()) end();
        tell_owners(this, page);
        if (!opening.is_gone() && leaving_) discard(std::exchange(leaving_, nullptr));
        throw;
    }
}

void SubPage::close()
{
    if (!content_) return;
    lv_obj_t *const page = page_of(content_);
    slide_away();
    tell_owners(this, page);
}

void SubPage::slide_away()
{
    ui_slide_page_out(page_of(content_), 0);
    if (const std::unique_ptr<ParkedFocus> focus = goes()) focus->give_back();
}

/* The open page goes without a slide; whoever calls this deletes it, once all have heard of it. */
void SubPage::end()
{
    if (!content_) return;
    ui_mark_page_leaving(page_of(content_));
    if (const std::unique_ptr<ParkedFocus> focus = goes()) focus->give_back();
}

/* An encoder's key may still click the button of a page that is leaving. */
void SubPage::back_cb(lv_event_t *event)
{
    lv_obj_t *button = lv_event_get_target_obj(event);
    SubPage *self = static_cast<SubPage *>(lv_obj_get_user_data(button));
    if (self && self->content_ && page_of(self->content_) == ui_page_of(button)) self->close();
}
