#include "presets.h"

#include <algorithm>
#include <iterator>

namespace timer {

bool is_preset(uint32_t seconds)
{
    return std::find(std::begin(PRESETS_S), std::end(PRESETS_S), seconds) != std::end(PRESETS_S);
}

}   // namespace timer
