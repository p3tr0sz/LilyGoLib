/**
 * @file  phone_settings.h
 * @brief What the watch says about its settings. The app has a page for each kind; the watch has few of them, and none can be changed
 *        from there.
 */
#pragma once

#include "to_phone.h"

namespace mesh_phone {

/* The Meshtastic version whose protocol was checked. The app cuts off what follows the last dot. */
inline constexpr char PROTOCOL_VERSION[] = "2.7.27.nucleo";

inline constexpr uint32_t CLIENT_MUTE = 1;          /* listens and talks, but passes nothing on */
inline constexpr uint32_t ALL_MODULES = 0x7FFFF;    /* as bits: the app does not offer what is left out */

/* The kinds are the numbers of the fields, from 1 on. */
inline constexpr uint32_t CONFIG_KINDS = 10, MODULE_KINDS = 13;

size_t write_config(uint32_t kind, const mesh::RadioPlan &plan, const Buffer &to);

/* false: the app would ask for more of it, which the watch does not have. */
bool has_module_config(uint32_t kind);
size_t write_module_config(uint32_t kind, const Buffer &to);        /* all of it is switched off */

}   // namespace mesh_phone
