#if defined(LVGL_HOST_TEST)
#include "label_text.h"

static bool has_dots(const std::string &text) { return text.size() >= 3 && text.compare(text.size() - 3, 3, "...") == 0; }

/* A label that is told to take its own text again gets the letters back that the dots replaced, until the next layout.
 * It needs memory, so only one with dots is told. */
std::string whole_text(lv_obj_t *label)
{
    const std::string shown = lv_label_get_text(label);
    if (lv_label_get_long_mode(label) != LV_LABEL_LONG_DOT || !has_dots(shown)) return shown;
    lv_label_set_text(label, nullptr);
    return lv_label_get_text(label);
}

bool ends_in_dots(lv_obj_t *label)
{
    lv_obj_update_layout(label);
    const std::string shown = lv_label_get_text(label);
    return has_dots(shown) && shown != whole_text(label);
}
#endif /* LVGL_HOST_TEST */
