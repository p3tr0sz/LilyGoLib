#include "this_watch.h"

#include "apps/ble-scan/application/app_id.h"
#include "apps/ble-scan/application/saved_options.h"
#include "hw_config.h"

#include <chrono>

namespace ble_scan {

namespace {

class ConfigFile final : public OptionsFile {
public:
    bool read(std::string &text) override { return hw_config_read(name().c_str(), text); }
    bool write(const std::string &text) override { return hw_config_write(name().c_str(), text); }

private:
    static std::string name() { return std::string(APP_ID) + ".json"; }
};

}   // namespace

uint32_t milliseconds()
{
    using namespace std::chrono;
    return static_cast<uint32_t>(duration_cast<std::chrono::milliseconds>(steady_clock::now().time_since_epoch()).count());
}

ScanOptionsStore &saved_options()
{
    static ConfigFile file;                                 /* both hold nothing themselves */
    static SavedOptions options(file, kept_values());
    return options;
}

}   // namespace ble_scan
