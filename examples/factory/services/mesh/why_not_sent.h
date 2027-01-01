/**
 * @file  why_not_sent.h
 * @brief Why a packet of this watch did not go on air.
 */
#pragma once

#include <cstdint>

namespace mesh {

/* Unknown: the radio did not say, the channel was always busy, or it was before the last start. */
enum class WhyNotSent : uint8_t { Unknown, RadioIsOff, HourIsUsed };

}   // namespace mesh
