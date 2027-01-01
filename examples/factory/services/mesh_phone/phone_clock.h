/**
 * @file  phone_clock.h
 * @brief The clock of the watch for a phone, which counts in UTC; the watch keeps the time that a person reads on it.
 */
#pragma once

#include <cstdint>

namespace mesh_phone {

class PhoneClock {
public:
    virtual uint32_t utc_of(int64_t shown) const = 0;      /* 0 stays 0: nobody knows the time */
    virtual bool set(uint32_t utc) = 0;                     /* false: the watch does not take it */

protected:
    ~PhoneClock() = default;
};

PhoneClock &clock_for_phone();

}   // namespace mesh_phone
