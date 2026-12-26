#include "editor_screen.h"

#include "screens.h"
#include "ui_kit/cards.h"
#include "ui_kit/keyboard.h"
#include "ui_kit/made.h"
#include "ui_kit/theme.h"

namespace qr_code {

static constexpr int32_t SMALL_SCREEN = 240;
static constexpr uint32_t ERROR_COLOR = 0xFF4444;

std::unique_ptr<AppScreen> create_editor_screen(const WatchInfo &watch)
{
    return std::make_unique<EditorScreen>(watch);
}

EditorScreen::~EditorScreen()
{
    disable_keyboard();
}

void EditorScreen::build(lv_obj_t *root)
{
    build_code_card(root);
    build_content_card(root);
    build_touch_keyboard();
    load(QrTemplate::Device);
}

static void scroll_to_focused_cb(lv_event_t *event)
{
    lv_obj_scroll_to_view_recursive(lv_event_get_target_obj(event), LV_ANIM_ON);
}

/* The encoder can stop at the code, which scrolls it into view. */
void EditorScreen::build_code_card(lv_obj_t *root)
{
    const bool is_small = lv_display_get_horizontal_resolution(nullptr) <= SMALL_SCREEN
                          || lv_display_get_vertical_resolution(nullptr) <= SMALL_SCREEN;
    card_.build(root, is_small ? 128 : 156);

    lv_obj_t *code = card_.code();
    lv_obj_add_flag(code, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_flag(code, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    lv_obj_set_style_outline_width(code, 2, LV_STATE_FOCUSED);
    lv_obj_set_style_outline_color(code, UI_COLOR_ACCENT, LV_STATE_FOCUSED);
    lv_obj_set_style_outline_opa(code, LV_OPA_80, LV_STATE_FOCUSED);
    lv_obj_set_style_outline_pad(code, 4, LV_STATE_FOCUSED);
    lv_obj_add_event_cb(code, scroll_to_focused_cb, LV_EVENT_FOCUSED, nullptr);
    lv_group_t *group = lv_group_get_default();
    if (group && lv_obj_get_group(code) != group) lv_group_add_obj(group, code);
}

void EditorScreen::build_content_card(lv_obj_t *root)
{
    lv_obj_t *card = ui_made(ui_create_card(root, "Content"));
    lv_obj_t *row = ui_made(ui_create_card_dropdown(card, LV_SYMBOL_LIST, "Template",
                                                    "Device\nWiFi\nGNSS\nCustom", 0, nullptr));
    lv_obj_t *templates = lv_obj_get_child(row, -1);
    lv_obj_set_width(templates, 128);
    lv_obj_add_event_cb(templates, picked_cb, LV_EVENT_VALUE_CHANGED, this);

    field_ = build_field(card);
    for (const lv_event_code_t code : { LV_EVENT_READY, LV_EVENT_DEFOCUSED, LV_EVENT_CLICKED, LV_EVENT_FOCUSED }) {
        lv_obj_add_event_cb(field_, field_cb, code, this);
    }
    ui_made(ui_create_card_item(card, LV_SYMBOL_EDIT, "Text", field_));

    row = ui_made(ui_create_card_button(card, LV_SYMBOL_REFRESH, "Generate", "Update", nullptr));
    lv_obj_add_event_cb(lv_obj_get_child(row, -1), update_cb, LV_EVENT_CLICKED, this);
}

lv_obj_t *EditorScreen::build_field(lv_obj_t *card)
{
    lv_obj_t *field = ui_made(lv_textarea_create(card));
    lv_obj_set_width(field, LV_PCT(100));
    lv_obj_set_height(field, 72);
    lv_textarea_set_max_length(field, QrText::MAX_LENGTH);
    lv_textarea_set_placeholder_text(field, "QR content");
    lv_obj_set_scrollbar_mode(field, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_style_bg_color(field, lv_color_hex(0x111111), 0);
    lv_obj_set_style_bg_opa(field, LV_OPA_COVER, 0);
    lv_obj_set_style_text_color(field, UI_COLOR_TEXT_PRIMARY, 0);
    lv_obj_set_style_border_color(field, UI_COLOR_DIVIDER, 0);
    lv_obj_set_style_border_width(field, 1, 0);
    lv_obj_set_style_radius(field, 6, 0);
    return field;
}

void EditorScreen::build_touch_keyboard()
{
    touch_keyboard_.reset(ui_made(lv_keyboard_create(lv_screen_active())));
    lv_obj_set_style_bg_color(touch_keyboard_.get(), UI_COLOR_CARD_BG, 0);
    lv_obj_set_style_bg_opa(touch_keyboard_.get(), LV_OPA_COVER, 0);
    lv_obj_add_flag(touch_keyboard_.get(), LV_OBJ_FLAG_HIDDEN);
}

void EditorScreen::picked_cb(lv_event_t *event)
{
    EditorScreen &self = *static_cast<EditorScreen *>(lv_event_get_user_data(event));
    self.load(template_in_row(lv_dropdown_get_selected(lv_event_get_target_obj(event))));
}

void EditorScreen::update_cb(lv_event_t *event)
{
    static_cast<EditorScreen *>(lv_event_get_user_data(event))->take_over_field();
}

void EditorScreen::load(QrTemplate kind)
{
    content_ = template_text(kind, watch_, content_);
    lv_textarea_set_text(field_, content_.c_str());
    show_field();
}

void EditorScreen::take_over_field()
{
    content_ = QrText(lv_textarea_get_text(field_));
    show_field();
}

/* The field, not content_: it counts characters, so accented text may be longer than QrText holds. */
void EditorScreen::show_field()
{
    const char *text = lv_textarea_get_text(field_);
    if (!text[0]) {
        card_.set_status("Content is empty.", lv_color_hex(ERROR_COLOR));
    } else if (card_.show_code(text)) {
        card_.set_status("QR updated.", UI_COLOR_ACCENT);
    } else {
        card_.set_status("QR data is too long.", lv_color_hex(ERROR_COLOR));
    }
}

void EditorScreen::field_cb(lv_event_t *event)
{
    EditorScreen &self = *static_cast<EditorScreen *>(lv_event_get_user_data(event));
    switch (lv_event_get_code(event)) {
    case LV_EVENT_READY:
    case LV_EVENT_DEFOCUSED:
        self.typing_ended();
        break;
    case LV_EVENT_CLICKED:
        self.field_clicked();
        break;
    case LV_EVENT_FOCUSED:
        if (lv_obj_has_state(self.field_, LV_STATE_EDITED)) enable_keyboard();
        break;
    default:
        break;
    }
}

void EditorScreen::typing_ended()
{
    if (touch_keyboard_) {
        lv_keyboard_set_textarea(touch_keyboard_.get(), nullptr);
        lv_obj_add_flag(touch_keyboard_.get(), LV_OBJ_FLAG_HIDDEN);
    }
    disable_keyboard();
    take_over_field();
}

void EditorScreen::field_clicked()
{
    if (lv_obj_has_state(field_, LV_STATE_EDITED)) {
        lv_group_set_editing(lv_obj_get_group(field_), false);
        disable_keyboard();
    } else if (touch_keyboard_) {
        lv_keyboard_set_textarea(touch_keyboard_.get(), field_);
        lv_obj_remove_flag(touch_keyboard_.get(), LV_OBJ_FLAG_HIDDEN);
    }
}

}   // namespace qr_code
