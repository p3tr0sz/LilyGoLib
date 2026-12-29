#include "number_text.h"

#include <cstdio>

namespace sd_card {

static NumberText with_tenths(uint64_t tenths, const char *unit)
{
    NumberText text;
    snprintf(text.data(), text.size(), "%lu.%lu %s", static_cast<unsigned long>(tenths / 10),
             static_cast<unsigned long>(tenths % 10), unit);
    return text;
}

static NumberText whole(uint64_t number, const char *unit)
{
    NumberText text;
    snprintf(text.data(), text.size(), "%lu %s", static_cast<unsigned long>(number), unit);
    return text;
}

NumberText speed_text(uint32_t hz)
{
    if (hz < 1000000) return whole(hz / 1000, "kHz");
    const uint32_t tenths = (hz + 50000) / 100000;
    return tenths % 10 == 0 ? whole(tenths / 10, "MHz") : with_tenths(tenths, "MHz");
}

NumberText size_text(uint64_t bytes)
{
    const uint64_t megabytes = bytes / (1024 * 1024);
    return megabytes < 1024 ? whole(megabytes, "MB") : with_tenths((megabytes * 10 + 512) / 1024, "GB");
}

NumberText rate_text(uint32_t bytes_per_second)
{
    return with_tenths((uint64_t{ bytes_per_second } * 10 + 512) / 1024, "KB/s");
}

}   // namespace sd_card
