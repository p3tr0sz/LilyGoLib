#include "mesh_screen.h"

#include "apps/mesh/application/mesh_status.h"
#include "look.h"
#include "text_row.h"
#include "ui_kit/cards.h"
#include "ui_kit/labels.h"
#include "ui_kit/link_row.h"
#include "ui_kit/made.h"
#include "ui_kit/pressed.h"
#include "ui_kit/theme.h"
#include "ui_kit/toast.h"

#include <cstdio>

namespace mesh {

static constexpr char NOT_SAVED[] = "This was not saved";

static MeshParts told_to(NewTexts &new_texts, MeshParts parts)
{
    parts.new_texts = &new_texts;
    return parts;
}

MeshScreen::MeshScreen(const ScreenParts &parts) : notice_(parts.notice), session_(told_to(*this, parts.node)) {}

AppInstance create_mesh_screen(const ScreenParts &parts)
{
    auto screen = std::make_unique<MeshScreen>(parts);
    AppInstance instance;
    instance.power = screen.get();
    instance.screen = std::move(screen);
    return instance;
}

void MeshScreen::build(lv_obj_t *root)
{
    keyboard_.begin(root);
    lv_obj_t *card = ui_made(ui_create_card(root, "Public channel"));
    status_ = ui_made(ui_create_note(card, ""));
    text_ = create_text_row(card, { LV_SYMBOL_EDIT, "Write", "to everybody", LONGEST_TEXT }, keyboard_, typed_cb, this);

    card = ui_made(ui_create_card(root, "Messages"));
    messages_.build(card);

    card = ui_made(ui_create_card(root, nullptr));
    nodes_link_ = ui_create_link_row(card, LV_SYMBOL_WIFI, "Nodes", "0", nodes_cb, this);
    names_link_ = ui_create_link_row(card, LV_SYMBOL_EDIT, "My name", "", names_cb, this);

    session_.open();
    build_choices(card);
    seen();
    if (session_.has_lost_history()) {
        ui_toast("Older messages and nodes could not be read", 4000);
        session_.lost_history_was_told();
    }
    show();
    timer_ = ui_start_timer(tick_cb, MeshSession::TICK_MS, this);
}

void MeshScreen::build_choices(lv_obj_t *card)
{
    lv_obj_t *const listening = create_switch(card, LV_SYMBOL_BELL, "Keep listening", session_.listening() == Listening::Always);
    lv_obj_add_event_cb(listening, listening_cb, LV_EVENT_VALUE_CHANGED, this);
    ui_made(ui_create_note(card, "A new message lights the display, also while this app is closed. Needs more battery."));
    lv_obj_t *const silent = create_switch(card, LV_SYMBOL_MUTE, "Silent", session_.presence() == Presence::Silent);
    lv_obj_add_event_cb(silent, silent_cb, LV_EVENT_VALUE_CHANGED, this);
    ui_made(ui_create_note(card, "Silent only listens and answers nobody. Others see this watch when you write or ask who is here."));
}

/* Whoever looks at the list needs nothing more. */
void MeshScreen::heard(const Message &message, const NodeNames &from)
{
    if (is_dark_ && session_.listening() == Listening::Always) notice_.heard(message, from);
}

void MeshScreen::tick_cb(lv_timer_t *timer)
{
    MeshScreen &self = *static_cast<MeshScreen *>(lv_timer_get_user_data(timer));
    self.session_.tick();
    if (!self.is_dark_) self.show_changes();
}

/* Also under the finger that lit the display: that one can press no row. */
void MeshScreen::screen_on()
{
    is_dark_ = false;
    seen();
    show();
}

void MeshScreen::show_changes()
{
    show_status();
    if (!ui_is_something_pressed()) show();
}

/* A list below another page waits until that one has gone: an encoder would reach its new rows. */
void MeshScreen::show()
{
    show_status();
    if (one_page_.content() || names_page_.is_open()) return;
    if (nodes_page_.content()) {
        if (drawn_nodes_ != session_.nodes_version()) draw_nodes();
        return;
    }
    if (drawn_messages_ != session_.messages_version()) draw_messages();
    if (linked_nodes_ != session_.nodes_version()) {
        char count[8];
        NodeList::Listed nodes;
        snprintf(count, sizeof(count), "%u", static_cast<unsigned>(session_.nodes().listened_to(nodes)));
        ui_set_link_value(nodes_link_, count);
        linked_nodes_ = session_.nodes_version();
    }
}

void MeshScreen::show_status()
{
    StatusText text;
    write_status(session_.radio_state(), session_.plan(), session_.channel().name, text);
    ui_label_set_text_if_changed(status_, text);
    lv_obj_set_style_text_color(status_, is_problem(session_.radio_state()) ? UI_COLOR_ERROR : UI_COLOR_TEXT_SECONDARY, 0);
}

/* With the name of the watch, which counts as a change of the messages. */
void MeshScreen::draw_messages()
{
    drawn_messages_ = session_.messages_version();
    ui_set_link_value(names_link_, session_.names().short_name);
    MeshSession::ShownMessages messages;
    messages_.draw(session_.shown_messages(messages), "Nothing heard yet. Whoever is on the public channel nearby is shown here.", [&](size_t index) {
        const Message &message = *messages[index];
        return ShownRow{ { message.from, message.id }, icon_of(message), color_of(message.delivery),
                         message_row(message, session_.names_of(message.from), session_.time_of_day()) };
    });
}

void MeshScreen::draw_nodes()
{
    drawn_nodes_ = session_.nodes_version();
    NodeList::Listed nodes;
    const auto row = [&](size_t index) {
        const Node &node = *nodes[index];
        return ShownRow{ { node.number, 0 }, LV_SYMBOL_WIFI, color_of(node), node_row(node, session_.time_of_day()) };
    };
    nodes_.draw(session_.nodes().listened_to(nodes), "No other node heard yet.", row);
    const size_t ignored = session_.nodes().ignored(nodes);
    ignored_.draw(ignored, "", row);
    lv_obj_set_flag(ignored_card_, LV_OBJ_FLAG_HIDDEN, ignored == 0);
}

void MeshScreen::silent_cb(lv_event_t *event)
{
    MeshScreen &self = *static_cast<MeshScreen *>(lv_event_get_user_data(event));
    const bool is_silent = lv_obj_has_state(lv_event_get_current_target_obj(event), LV_STATE_CHECKED);
    if (!self.session_.set_presence(is_silent ? Presence::Silent : Presence::Announced)) ui_toast(NOT_SAVED);
}

void MeshScreen::listening_cb(lv_event_t *event)
{
    MeshScreen &self = *static_cast<MeshScreen *>(lv_event_get_user_data(event));
    const bool is_wanted = lv_obj_has_state(lv_event_get_current_target_obj(event), LV_STATE_CHECKED);
    if (!self.session_.set_listening(is_wanted ? Listening::Always : Listening::WhileOpen)) ui_toast(NOT_SAVED);
}

void MeshScreen::ignore_cb(lv_event_t *event)
{
    static_cast<MeshScreen *>(lv_event_get_user_data(event))->ignore_or_not(lv_event_get_current_target_obj(event));
}

/* The switch goes back when nothing came of it. */
void MeshScreen::ignore_or_not(lv_obj_t *ignored)
{
    const Kept kept = lv_obj_has_state(ignored, LV_STATE_CHECKED) ? session_.ignore(opened_node_) : session_.listen_to(opened_node_);
    if (kept == Kept::NotSaved) ui_toast(NOT_SAVED);
    if (kept == Kept::Yes || kept == Kept::NotSaved) return;
    lv_obj_remove_state(ignored, LV_STATE_CHECKED);
    ui_toast(kept == Kept::TooMany ? "Too many are ignored" : "This node is not known any more");
}

static const char *what_happened(SendResult result)
{
    switch (result) {
    case SendResult::Queued:
    case SendResult::Empty: break;
    case SendResult::TooLong: return "Too long to send";
    case SendResult::TooSoon: return "Not more than once a minute";
    case SendResult::TooManyWaiting: return "Too many are waiting";
    case SendResult::RadioIsOff: return "The radio is off";
    }
    return nullptr;
}

/* What was not sent stays in the field. */
void MeshScreen::send()
{
    const SendResult result = session_.send_text(lv_textarea_get_text(text_));
    if (result == SendResult::Queued) lv_textarea_set_text(text_, "");
    if (const char *const problem = what_happened(result)) ui_toast(problem);
}

void MeshScreen::announce_cb(lv_event_t *event)
{
    const char *const problem = what_happened(static_cast<MeshScreen *>(lv_event_get_user_data(event))->session_.announce());
    ui_toast(problem ? problem : "Asking everybody nearby");
}

void MeshScreen::open_nodes(lv_obj_t *from)
{
    const auto build = [this](lv_obj_t *page) {
        lv_obj_t *const card = ui_made(ui_create_card(page, nullptr));
        lv_obj_t *const button = ui_row_control(ui_made(ui_create_card_button(card, LV_SYMBOL_REFRESH, "Nearby", "Who is here?", nullptr)));
        lv_obj_add_event_cb(button, announce_cb, LV_EVENT_CLICKED, this);
        ui_made(ui_create_note(card, "Tells everybody that this watch is here. Most nodes answer only once in 12 hours."));
        nodes_.build(ui_made(ui_create_card(page, nullptr)));
        ignored_card_ = ui_made(ui_create_card(page, "Ignored"));
        ignored_.build(ignored_card_);
    };
    if (nodes_page_.open(from, "Nodes", build)) draw_nodes();
}

template <size_t COUNT> static void add_details(lv_obj_t *card, const std::array<Detail, COUNT> &details)
{
    for (const Detail &detail : details) ui_made(ui_create_card_info(card, nullptr, detail.title, detail.value));
}

/* Does nothing for a message that has gone since the list was drawn. */
void MeshScreen::open_message(const RowKey &key, lv_obj_t *row)
{
    const Message *const message = session_.messages().find(key.node, key.id);
    if (!message) return;
    one_page_.open(row, "Message", [&](lv_obj_t *page) {
        create_whole_text(ui_made(ui_create_card(page, nullptr)), message->text);
        add_details(ui_made(ui_create_card(page, nullptr)),
                    message_details(*message, session_.names_of(message->from), session_.time_of_day()));
    });
}

void MeshScreen::open_node(const RowKey &key, lv_obj_t *row)
{
    const Node *const node = session_.nodes().find(key.node);
    if (!node) return;
    opened_node_ = key.node;
    one_page_.open(row, "Node", [&](lv_obj_t *page) {
        lv_obj_t *card = ui_made(ui_create_card(page, nullptr));
        lv_obj_add_event_cb(create_switch(card, LV_SYMBOL_CLOSE, "Ignore", node->is_ignored), ignore_cb, LV_EVENT_VALUE_CHANGED, this);
        ui_made(ui_create_note(card, "Hides what it writes, and it gets no answer."));
        card = ui_made(ui_create_card(page, nullptr));
        create_whole_text(card, node->names.long_name);
        add_details(card, node_details(*node, session_.time_of_day()));
    });
}

void MeshScreen::typed_cb(lv_event_t *event) { static_cast<MeshScreen *>(lv_event_get_user_data(event))->send(); }

void MeshScreen::nodes_cb(lv_event_t *event)
{
    static_cast<MeshScreen *>(lv_event_get_user_data(event))->open_nodes(lv_event_get_current_target_obj(event));
}

void MeshScreen::names_cb(lv_event_t *event)
{
    static_cast<MeshScreen *>(lv_event_get_user_data(event))->names_page_.open(lv_event_get_current_target_obj(event));
}

}   // namespace mesh
