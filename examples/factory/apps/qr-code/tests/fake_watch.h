/**
 * @file  fake_watch.h
 * @brief A watch with whatever name, network and position a test needs. It counts the questions about the
 *        position, because asking the real receiver has a side effect.
 */
#pragma once

#include "apps/qr-code/domain/qr_text.h"

#include <stdio.h>
#include <string>

namespace qr_code {

class FakeWatch final : public WatchInfo {
public:
    void connect_to(const char *name, const char *ip)
    {
        snprintf(network_.name, sizeof(network_.name), "%s", name);
        snprintf(network_.ip, sizeof(network_.ip), "%s", ip);
        is_connected_ = true;
    }

    void stand_at(double latitude, double longitude)
    {
        position_ = { latitude, longitude };
        has_fix_ = true;
    }

    const char *device_name() const override { return name.c_str(); }
    MacAddress mac_address() const override { return mac; }

    bool find_network(WiFiNetwork &network) const override
    {
        network = network_;
        return is_connected_;
    }

    bool has_gnss() const override { return is_gnss_built_in; }

    bool find_position(Position &position) const override
    {
        position_questions++;
        position = position_;
        return has_fix_;
    }

    std::string name = "Watch";
    MacAddress mac = {};
    bool is_gnss_built_in = true;
    mutable int position_questions = 0;

private:
    WiFiNetwork network_ = {};
    Position position_ = {};
    bool is_connected_ = false;
    bool has_fix_ = false;
};

inline std::string shown(const QrText &text)
{
    return text.c_str();
}

}   // namespace qr_code
