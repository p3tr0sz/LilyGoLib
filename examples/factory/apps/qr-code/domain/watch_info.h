/**
 * @file  watch_info.h
 * @brief What the app needs to know about the watch. infrastructure/ asks the hardware, tests make it up.
 */
#pragma once

#include <array>
#include <stdint.h>

namespace qr_code {

typedef std::array<uint8_t, 6> MacAddress;

struct WiFiNetwork {
    char name[33];          /* an SSID has at most 32 bytes */
    char ip[16];
};

struct Position {
    double latitude;
    double longitude;
};

class WatchInfo {
public:
    virtual const char *device_name() const = 0;
    virtual MacAddress mac_address() const = 0;
    virtual bool find_network(WiFiNetwork &network) const = 0;  /* false: not connected */
    virtual bool has_gnss() const = 0;                          /* is it in this build? */
    virtual bool find_position(Position &position) const = 0;   /* false: no fix */

protected:
    ~WatchInfo() = default;
};

}   // namespace qr_code
