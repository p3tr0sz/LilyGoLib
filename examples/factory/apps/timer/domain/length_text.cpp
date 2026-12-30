#include "length_text.h"

#include <algorithm>
#include <cstddef>
#include <cstdio>

namespace timer {

void write_length(uint32_t seconds, LengthText &out)
{
    const struct { unsigned number; const char *unit; } parts[] = {
        { seconds / 3600, "h" }, { seconds / 60 % 60, "min" }, { seconds % 60, "s" },
    };
    int count = 0;
    for (const auto &part : parts) count += part.number != 0;
    if (count == 3) {
        snprintf(out, sizeof(out), "%u:%02u:%02u", parts[0].number, parts[1].number, parts[2].number);
        return;
    }
    const char *const between = count == 1 ? "\n" : " ";
    size_t length = 0;
    out[0] = 0;
    for (const auto &part : parts) {
        if (!part.number) continue;
        length += snprintf(out + length, sizeof(out) - length, "%s%u%s%s", length ? "\n" : "", part.number, between, part.unit);
    }
}

void write_length_on_one_line(uint32_t seconds, LengthText &out)
{
    write_length(seconds, out);
    std::replace(out, out + sizeof(out), '\n', ' ');
}

}   // namespace timer
