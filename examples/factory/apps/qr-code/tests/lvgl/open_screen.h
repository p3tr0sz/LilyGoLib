/**
 * @file  open_screen.h
 * @brief A screen of the app, opened on a page of its own.
 */
#pragma once

#include "apps/qr-code/tests/fake_watch.h"
#include "apps/qr-code/ui/screens.h"
#include "ui_kit/tests/lvgl/app_on_page.h"

namespace qr_code {

enum Row { DEVICE, WIFI, POSITION, CUSTOM };

class OpenScreen : public AppOnPage {
public:
    typedef std::unique_ptr<AppScreen> (*Create)(const WatchInfo &watch);

    OpenScreen(Create create, const FakeWatch &with) : watch(with) { open(create(watch)); }
    ~OpenScreen() { close(); }      /* it uses `watch` */

    void pick(uint32_t row)
    {
        lv_dropdown_set_selected(templates(), row);
        lv_obj_send_event(templates(), LV_EVENT_VALUE_CHANGED, nullptr);
    }

    lv_obj_t *templates() { return part(&lv_dropdown_class); }

    /* Under the code, in the first card. */
    std::string status() { return lv_label_get_text(lv_obj_get_child(lv_obj_get_child(page(), 0), -1)); }

    FakeWatch watch;
};

}   // namespace qr_code
