#include "day_name.h"

namespace steps {

const char *short_day_name(int32_t day)
{
    static constexpr const char *FROM_THE_FIRST_OF_1970[] = { "Thu", "Fri", "Sat", "Sun", "Mon", "Tue", "Wed" };
    const int32_t place = day % 7;
    return FROM_THE_FIRST_OF_1970[place < 0 ? place + 7 : place];
}

}   // namespace steps
