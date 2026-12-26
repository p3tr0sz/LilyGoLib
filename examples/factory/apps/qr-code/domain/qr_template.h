/**
 * @file  qr_template.h
 * @brief The ready-made contents to pick from.
 */
#pragma once

#include "qr_text.h"

namespace qr_code {

enum class QrTemplate { Device, WiFi, Position, Custom };

/* The rows of the list are in the order above; without GNSS the list has no row for the position.
 * A row that does not exist is Device. */
QrTemplate template_in_row(uint32_t row);
QrTemplate template_in_row_without_gnss(uint32_t row);

/* `current` is what the code holds now: Custom keeps it, and starts with a web address when it is empty. */
QrText template_text(QrTemplate kind, const WatchInfo &watch, const QrText &current);

}   // namespace qr_code
