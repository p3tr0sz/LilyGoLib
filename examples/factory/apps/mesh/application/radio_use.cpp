#include "radio_use.h"

#include "app_id.h"

namespace mesh {

static_assert(std::is_trivially_copyable<RadioUse>::value && sizeof(RadioUse) <= KeptValues::MOST_BYTES, "it cannot be kept");

RadioUse kept_radio_use(const KeptValues &kept)
{
    RadioUse use;
    kept.read(APP_ID, &use, sizeof(use));
    return use;
}

/* Without memory for it the app goes on with what it knows. */
void keep_radio_use(KeptValues &kept, const RadioUse &use)
{
    kept.keep(APP_ID, &use, sizeof(use));
}

}   // namespace mesh
