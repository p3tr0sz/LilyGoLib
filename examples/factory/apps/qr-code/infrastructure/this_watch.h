/**
 * @file  this_watch.h
 * @brief The watch the app runs on, asked through the old hardware layer until services for the device,
 *        Wi-Fi and position exist.
 */
#pragma once

#include "apps/qr-code/domain/watch_info.h"

namespace qr_code {

const WatchInfo &this_watch();      /* has no state; always valid */

}   // namespace qr_code
