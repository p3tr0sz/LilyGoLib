#if defined(LVGL_HOST_TEST)
/**
 * @file  shared_headers_test.cpp
 * @brief The headers of the shared widgets are enough by themselves: a screen in apps/<id>/ui builds with them and
 *        LVGL alone, for a board without the watch UI too. Most of what they declare is defined in ui_tools.cpp,
 *        ui_watch_pages.cpp and ui_theme.cpp, so it is only named here and not called.
 */
#include "ui_kit/cards.h"
#include "ui_kit/fonts.h"
#include "ui_kit/keyboard.h"
#include "ui_kit/theme.h"

#include <type_traits>

template <typename Expected, typename Function> static constexpr bool is_a(Function *)
{
    return std::is_same<Expected, Function>::value;
}

typedef lv_obj_t *Choice(lv_obj_t *, const char *, const char *, const char *, uint8_t, lv_event_cb_t);
static_assert(is_a<lv_obj_t *(lv_obj_t *, const char *)>(ui_create_card), "a card");
static_assert(is_a<lv_obj_t *(lv_obj_t *, const char *, const char *, lv_obj_t *)>(ui_create_card_item), "a row");
static_assert(is_a<Choice>(ui_create_card_picker) && is_a<Choice>(ui_create_card_dropdown), "a choice");
static_assert(is_a<lv_obj_t *(lv_obj_t *, const char *, const char *, const char *, lv_event_cb_t)>(ui_create_card_button), "a button");
static_assert(is_a<lv_obj_t *(lv_obj_t *, const char *, const char *, const char *, const char *, lv_color_t, lv_event_cb_t,
                              void *)>(ui_create_card_signal_row), "a row of two lines");
static_assert(is_a<const lv_font_t *()>(ui_caption_font), "a font");
static_assert(is_a<void()>(enable_keyboard) && is_a<void()>(disable_keyboard), "the keys");
static_assert(std::is_same<decltype(UI_COLOR_ACCENT), lv_color_t>::value
              && std::is_same<decltype(ui_active_card_bg), uint32_t>::value, "the colours");
#endif /* LVGL_HOST_TEST */
