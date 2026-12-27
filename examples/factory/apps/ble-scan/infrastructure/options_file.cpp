#include "options_file.h"

#include "apps/ble-scan/application/app_id.h"
#include "apps/ble-scan/application/saved_options.h"
#include "hw_config.h"

namespace ble_scan {

namespace {

class ConfigFile final : public OptionsFile {
public:
    bool read(std::string &text) const override { return hw_config_read(name().c_str(), text); }
    bool write(const std::string &text) const override { return hw_config_write(name().c_str(), text); }

private:
    static std::string name() { return std::string(APP_ID) + ".json"; }
};

}   // namespace

const ScanOptionsStore &saved_options()
{
    static const ConfigFile file;
    static const SavedOptions options(file, kept_values());
    return options;
}

}   // namespace ble_scan
