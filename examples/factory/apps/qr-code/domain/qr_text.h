/**
 * @file  qr_text.h
 * @brief The text inside a QR code, and how the app writes one about the watch.
 *
 * A fixed buffer: these are built in LVGL callbacks, where a failed allocation could not be handled.
 */
#pragma once

#include "watch_info.h"

#include <stddef.h>

namespace qr_code {

class QrText {
public:
    static constexpr size_t MAX_LENGTH = 255;       /* bytes; what does not fit is cut off */

    QrText() = default;
    explicit QrText(const char *text) { append(text); }

    void append(const char *text);                  /* nullptr adds nothing */

    /* With a backslash before what separates the fields of a Wi-Fi code. Never ends in half a pair. */
    void append_escaped(const char *text);

    const char *c_str() const { return text_; }
    size_t length() const { return length_; }
    bool is_empty() const { return length_ == 0; }

private:
    char text_[MAX_LENGTH + 1] = {};
    size_t length_ = 0;
};

QrText device_text(const WatchInfo &watch);
QrText wifi_text(const WatchInfo &watch);           /* joins the network if it is open, or says there is none */
QrText position_text(const WatchInfo &watch);       /* opens a map, or says why it cannot */

}   // namespace qr_code
