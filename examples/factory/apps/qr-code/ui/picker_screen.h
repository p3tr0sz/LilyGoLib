/**
 * @file  picker_screen.h
 * @brief The screen of the watch: the code of the picked template, and under it the text it holds.
 */
#pragma once

#include "apps/qr-code/domain/qr_template.h"
#include "code_card.h"
#include "core/app/app_instance.h"
#include "services/display/display.h"

namespace qr_code {

class PickerScreen final : public AppScreen {
public:
    explicit PickerScreen(const WatchInfo &watch) : watch_(watch) {}

    void build(lv_obj_t *root) override;

private:
    static void picked_cb(lv_event_t *event);
    void show(QrTemplate kind);

    const WatchInfo &watch_;
    CodeCard card_;
    ScreenStaysOn while_it_is_scanned_;
};

}   // namespace qr_code
