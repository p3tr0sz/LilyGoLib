/**
 * @file  haptic_store.h
 * @brief Where the choices are kept: hal/ writes them into settings.json. false: not written.
 */
#pragma once

#include <cstdint>

class HapticStore {
public:
    virtual bool save_tap_effect(uint8_t effect) = 0;
    virtual bool save_switch(bool is_on) = 0;

protected:
    ~HapticStore() = default;
};
