/**
 * @file  names_page.h
 * @brief The page on which a person gives the watch its two names.
 */
#pragma once

#include "apps/mesh/application/screen_parts.h"
#include "screen_keyboard.h"
#include "ui_kit/sub_page.h"

namespace mesh {

class NamesPage {
public:
    explicit NamesPage(MeshSession &session) : session_(session) {}

    void open(lv_obj_t *from);
    bool is_open() const { return page_.content() != nullptr; }

private:
    static void typed_cb(lv_event_t *event);
    void build(lv_obj_t *page);
    void take_over();
    void show_names();

    MeshSession &session_;
    ScreenKeyboard keyboard_;
    lv_obj_t *long_name_ = nullptr, *short_name_ = nullptr;     /* while the page is open */
    SubPage page_;
};

}   // namespace mesh
