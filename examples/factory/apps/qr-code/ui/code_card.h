/**
 * @file  code_card.h
 * @brief The card with the QR code and the line of text under it. Its widgets belong to the page.
 */
#pragma once

#include <lvgl.h>

namespace qr_code {

class CodeCard {
public:
    void build(lv_obj_t *page, int32_t code_size);

    /* false: too long for a code of this size, which is empty now. */
    bool show_code(const char *text);

    void set_status(const char *text);
    void set_status(const char *text, lv_color_t color);

    lv_obj_t *code() const { return code_; }
    lv_obj_t *status() const { return status_; }

private:
    void build_code(lv_obj_t *card, int32_t size);

    lv_obj_t *code_ = nullptr;
    lv_obj_t *status_ = nullptr;
};

}   // namespace qr_code
