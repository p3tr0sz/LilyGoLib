#include "message_view.h"

#include "click_soon.h"
#include "core/memory/memory_room.h"
#include "hasty_press.h"
#include "key_holder.h"
#include "made.h"
#include "message_look.h"
#include "screen_size.h"

#include <initializer_list>
#include <memory>

namespace {

uint32_t s_messages_shown = 0;

struct MessageDeleter {
    void operator()(lv_obj_t *box) const { lv_msgbox_close(box); }
};

/* LVGL puts new buttons into the default group. */
class NewButtonsGoTo {
public:
    explicit NewButtonsGoTo(lv_group_t *group) : before_(lv_group_get_default()) { lv_group_set_default(group); }
    ~NewButtonsGoTo() { lv_group_set_default(before_); }
    NewButtonsGoTo(const NewButtonsGoTo &) = delete;
    NewButtonsGoTo &operator=(const NewButtonsGoTo &) = delete;

private:
    lv_group_t *before_;
};

void give_keys_back_cb(lv_event_t *event) { delete static_cast<KeyHolder *>(lv_event_get_user_data(event)); }

void tapped_beside_cb(lv_event_t *event) { ui_click_soon(static_cast<lv_obj_t *>(lv_event_get_user_data(event))); }

void click_with_a_tap_anywhere(lv_obj_t *box, lv_obj_t *button)
{
    for (lv_obj_t *area : { box, lv_msgbox_get_header(box), lv_msgbox_get_content(box) }) {
        lv_obj_add_event_cb(area, tapped_beside_cb, LV_EVENT_CLICKED, button);
    }
}

}   // namespace

lv_obj_t *ui_message_button(lv_obj_t *box, size_t number)
{
    return lv_obj_get_child(lv_msgbox_get_footer(box), static_cast<int32_t>(number));
}

lv_obj_t *ui_message_text(lv_obj_t *box)
{
    return lv_obj_get_child(lv_msgbox_get_content(box), 0);
}

lv_obj_t *ui_show_message(const char *title, const char *text, const char *const *buttons, size_t count, MessageStyle style)
{
    if (!memory_has_room_for(HeapToAsk::kPsram, UI_ROOM_FOR_MESSAGE)) throw std::bad_alloc();
    auto keys = std::make_unique<KeyHolder>();
    const NewButtonsGoTo group(keys->group());
    std::unique_ptr<lv_obj_t, MessageDeleter> box(ui_made(lv_msgbox_create(nullptr)));
    lv_obj_t *const title_label = ui_made(lv_msgbox_add_title(box.get(), title));
    lv_obj_t *const text_label = ui_made(lv_msgbox_add_text(box.get(), text));
    for (size_t i = 0; i < count; i++) ui_made(lv_msgbox_add_footer_button(box.get(), buttons[i]));
    ui_style_message(box.get(), title_label, text_label, style);

    lv_obj_t *const content = lv_msgbox_get_content(box.get());     /* a long text can be scrolled */
    lv_obj_add_flag(content, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(content, LV_DIR_VER);

    lv_obj_t *const last = ui_message_button(box.get(), count - 1);
    ui_enable_message_back(box.get(), last);
    if (count == 1 && !ui_is_small_screen()) click_with_a_tap_anywhere(box.get(), last);
    if (style == MessageStyle::AdvisesAgainst) {
        for (size_t i = 0; i < count; i++) ui_ignore_hasty_presses(ui_message_button(box.get(), i));
    }
    lv_group_focus_obj(last);
    lv_obj_add_state(last, LV_STATE_FOCUS_KEY);
    lv_obj_add_event_cb(box.get(), give_keys_back_cb, LV_EVENT_DELETE, keys.release());
    s_messages_shown++;
    return box.release();
}

uint32_t ui_messages_shown()
{
    return s_messages_shown;
}
