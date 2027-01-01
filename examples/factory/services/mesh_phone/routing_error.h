/**
 * @file  routing_error.h
 * @brief What the phone is told about a packet of its own, as the app knows these numbers.
 */
#pragma once

#include <cstdint>

namespace mesh_phone {

enum class RoutingError : uint8_t {
    None = 0,                   /* it arrived, or was done */
    NoRadio = 4,
    NobodyHeardIt = 5,
    NoSuchChannel = 6,
    TooLong = 7,
    HasUsedItsTime = 9,         /* what the law allows in an hour */
    MakesNoSense = 32,
    NotAllowed = 33,            /* this watch does not do that, or not for a phone */
    TooMany = 38,
};

}   // namespace mesh_phone
