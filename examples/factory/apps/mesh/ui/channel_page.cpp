#include "channel_page.h"

#include "look.h"
#include "text_row.h"
#include "ui_kit/cards.h"
#include "ui_kit/made.h"
#include "ui_kit/toast.h"

namespace mesh {

void ChannelPage::open(ChannelNumber channel, lv_obj_t *from)
{
    channel_ = channel;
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
    if (!message_page_.content() && drawn_ != session_.messages_version()) draw();
}

void ChannelPage::draw()
{
    ShownMessages messages;
    const bool is_drawn = messages_.draw(session_.shown_messages(channel_, messages),
                                         "Nothing heard yet. What others nearby write on this channel is shown here.", [&](size_t index) {
        const Message &message = *messages[index];
        return ShownRow{ { message.from, message.id }, icon_of(message), color_of(message.delivery),
                         message_row(message, session_.names_of(message.from), session_.time_of_day()) };
    });
    if (is_drawn) session_.mark_read(channel_);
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
