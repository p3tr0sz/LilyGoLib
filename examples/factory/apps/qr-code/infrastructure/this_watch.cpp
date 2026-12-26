#include "this_watch.h"

#include "hal_interface.h"
#include "services/board/board.h"

namespace qr_code {

namespace {

class ThisWatch final : public WatchInfo {
public:
    const char *device_name() const override { return hw_get_variant_name(); }

    MacAddress mac_address() const override
    {
        MacAddress mac = {};
        hw_get_mac(mac.data());
        return mac;
    }

    bool find_network(WiFiNetwork &network) const override
    {
        if (hw_get_wifi_status() != WL_CONNECTED) return false;
        hw_get_wifi_ssid(network.name, sizeof(network.name));
        hw_get_ip_address(network.ip, sizeof(network.ip));
        return true;
    }

#if defined(EXCLUDE_GPS)
    bool has_gnss() const override { return false; }
    bool find_position(Position &) const override { return false; }
#else
    bool has_gnss() const override { return true; }

    bool find_position(Position &position) const override
    {
        gps_params_t gps = {};
        hw_get_gps_info(gps);
        position = { gps.lat, gps.lng };
        return gps.location_valid;
    }
#endif
};

const ThisWatch THIS_WATCH;

}   // namespace

const WatchInfo &this_watch()
{
    return THIS_WATCH;
}

}   // namespace qr_code
