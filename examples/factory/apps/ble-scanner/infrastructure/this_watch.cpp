#include "this_watch.h"

#include "services/kept_until_restart/kept_until_restart.h"

#include <chrono>

namespace ble_scanner {

static constexpr const char *APP_ID = "ble-scan";

namespace {

class OptionsUntilRestart final : public ScanOptionsStore {
public:
    ScanOptions load() const override { return kept_until_restart(APP_ID, ScanOptions()); }
    /* Without memory for it the options only last until the app closes. */
    void save(const ScanOptions &options) override { keep_until_restart(APP_ID, options); }
};

}   // namespace

uint32_t milliseconds()
{
    using namespace std::chrono;
    return static_cast<uint32_t>(duration_cast<std::chrono::milliseconds>(steady_clock::now().time_since_epoch()).count());
}

ScanOptionsStore &options_until_restart()
{
    static OptionsUntilRestart store;       /* holds nothing itself */
    return store;
}

}   // namespace ble_scanner
