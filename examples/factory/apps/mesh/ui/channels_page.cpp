#include "channels_page.h"

#include "ui_kit/cards.h"
#include "ui_kit/made.h"
#include "ui_kit/theme.h"

namespace mesh {

void ChannelsPage::open(lv_obj_t *from)
{
    const auto build = [this](lv_obj_t *page) { channels_.build(ui_made(ui_create_card(page, nullptr))); };
    if (page_.open(from, "Channels", build)) draw();
}

/* The list waits below the page of a channel, as that one does below the page of a message. */
void ChannelsPage::show_changes()
{
    if (channel_page_.is_open()) return channel_page_.show_changes();
    if (drawn_ != session_.messages_version()) draw();
}

void ChannelsPage::draw()
{
    const bool is_drawn = channels_.draw(session_.channels().size(), "", [this](size_t index) {
        const ChannelNumber number = static_cast<ChannelNumber>(index);
        ShownMessages messages;
        const Message *const last = session_.shown_messages(number, messages) ? messages[0] : nullptr;
        const size_t new_ones = session_.new_messages(number);
        return ShownRow{ { 0, number }, LV_SYMBOL_ENVELOPE, new_ones ? UI_COLOR_ACCENT : UI_COLOR_TEXT_SECONDARY,
                         channel_row(session_.channels()[number], last, last ? session_.names_of(last->from) : NodeNames{}, new_ones) };
    });
    drawn_ = is_drawn ? std::optional(session_.messages_version()) : std::nullopt;
}

}   // namespace mesh
