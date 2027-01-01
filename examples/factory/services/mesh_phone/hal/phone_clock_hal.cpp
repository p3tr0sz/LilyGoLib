#include "../phone_clock.h"

#include "hal_interface.h"
#include "services/clock/clock.h"

#include <cstdlib>
#include <ctime>

namespace mesh_phone {

static constexpr int64_t CLOSE_ENOUGH_S = 2;       /* the phone says it at each connection: the alarms need not look anew for that */

namespace {

class WatchClock final : public PhoneClock {
public:
    uint32_t utc_of(int64_t shown) const override
    {
        if (shown <= 0) return 0;
        const time_t seconds = static_cast<time_t>(shown);
        struct tm read = {};
        gmtime_r(&seconds, &read);
        read.tm_isdst = -1;
        const time_t utc = mktime(&read);
        return utc > 0 ? static_cast<uint32_t>(utc) : 0;
    }

    bool set(uint32_t utc) override
    {
        const auto shown = time_of_day_now();
        if (shown && std::llabs(static_cast<int64_t>(utc_of(*shown)) - static_cast<int64_t>(utc)) <= CLOSE_ENOUGH_S) return true;
        const time_t seconds = static_cast<time_t>(utc);
        struct tm local = {};
        localtime_r(&seconds, &local);
        if (!hw_set_date_time(local)) return false;
        hw_write_rtc_from_system_time();
        return true;
    }
};

}   // namespace

PhoneClock &clock_for_phone()
{
    static WatchClock clock;
    return clock;
}

}   // namespace mesh_phone
