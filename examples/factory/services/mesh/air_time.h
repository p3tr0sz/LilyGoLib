/**
 * @file  air_time.h
 * @brief How long a LoRa packet is on air.
 */
#pragma once

#include "radio_plan.h"

#include <cstddef>

namespace mesh {

/* With a header and a checksum. Rounded up. `length`: up to 255 bytes. */
uint32_t air_time_ms(const Modem &modem, size_t length);

}   // namespace mesh
