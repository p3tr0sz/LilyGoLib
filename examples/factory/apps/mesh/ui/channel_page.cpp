#include "channel_page.h"

#include "look.h"
#include "text_row.h"
#include "ui_kit/cards.h"
#include "ui_kit/made.h"
#include "ui_kit/on_top.h"
#include "ui_kit/toast.h"

namespace mesh {

void ChannelPage::open(ChannelNumber channel, lv_obj_t *from)
{
    channel_ = channel;
    read_.reset();
    if (page_.open(from, channel_title(session_.channels()[channel]), [this](lv_obj_t *page) { build(page); })) draw();
}

void ChannelPage::build(lv_obj_t *page)
{
    keyboard_.begin(page);
    text_ = create_text_row(ui_made(ui_create_card(page, nullptr)), { LV_SYMBOL_EDIT, "Write", "to everybody", LONGEST_TEXT }, keyboard_,
                            typed_cb, this);
    messages_.build(ui_made(ui_create_card(page, nullptr)));
}

/* The list below the page of a message waits until that one has gone: an encoder would reach its new rows. */
void ChannelPage::show_changes()
{
    if (message_page_.content()) return;
    if (drawn_ != session_.messages_version() || !is_all_drawn_) draw();
    if (is_all_drawn_ && read_ != drawn_ && is_in_sight()) mark_read();
}

/* Its middle: not before it has slid in halfway, nor below the page or keyboard for typing, a message or an alarm. */
bool ChannelPage::is_in_sight() const
{
    lv_area_t area;
    lv_obj_get_coords(page_.content(), &area);
    return ui_is_on_top_at(page_.content(), { (area.x1 + area.x2) / 2, (area.y1 + area.y2) / 2 });
}

/* That is no change to draw. */
void ChannelPage::mark_read()
{
    session_.mark_read(channel_);
    drawn_ = read_ = session_.messages_version();
}

void ChannelPage::draw()
{
    ShownMessages messages;
    is_all_drawn_ = messages_.draw(session_.shown_messages(channel_, messages),
                                   "Nothing heard yet. What others nearby write on this channel is shown here.", [&](size_t index) {
        const Message &message = *messages[index];
        return ShownRow{ { message.from, message.id }, icon_of(message), color_of(message.delivery),
                         message_row(message, session_.names_of(message.from), session_.time_of_day()) };
    });
    drawn_ = session_.messages_version();
}

/* What was not sent stays in the field. */
void ChannelPage::send()
{
    const SendResult result = session_.send_text(channel_, lv_textarea_get_text(text_));
    if (result == SendResult::Queued) lv_textarea_set_text(text_, "");
    if (const char *const problem = why_not_sent(result)) ui_toast(problem);
}

void ChannelPage::typed_cb(lv_event_t *event) { static_cast<ChannelPage *>(lv_event_get_user_data(event))->send(); }

/* Does nothing for a message that has gone since the list was drawn. */
void ChannelPage::open_message(const RowKey &key, lv_obj_t *row)
{
    const Message *const message = session_.messages().find(key.node, key.id);
    if (!message) return;
    message_page_.open(row, "Message", [&](lv_obj_t *page) {
        create_whole_text(ui_made(ui_create_card(page, nullptr)), message->text);
        add_details(ui_made(ui_create_card(page, nullptr)),
                    message_details(*message, session_.names_of(message->from), session_.time_of_day()));
    });
}

}   // namespace mesh
