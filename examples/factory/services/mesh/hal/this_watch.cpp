#include "../mesh.h"

#include "hal_interface.h"
#include "mesh_files.h"
#include "services/board/board.h"
#include "services/clock/clock.h"

#ifdef ARDUINO
#include <esp_random.h>
#else
#include <random>
#endif

namespace mesh {

/* The simulator has no address, and always is the same node. */
static MacAddress mac_address()
{
    MacAddress mac = { 0x02, 0x00, 0x00, 0x00, 0x00, 0x01 };
    hw_get_mac(mac.data());
    return mac;
}

static uint32_t random_number()
{
#ifdef ARDUINO
    return esp_random();
#else
    return std::random_device()();
#endif
}

bool can_be_a_node()
{
#if defined(ARDUINO) && (defined(EXCLUDE_LORA) || !defined(ARDUINO_LILYGO_LORA_SX1262))
    return false;
#else
    return lora_radio_is_there();
#endif
}

MeshParts this_watch(const AppMemory &memory)
{
    return { lora_radio(), settings_file(), history_file(), kept_values(), milliseconds_since_start, time_of_day_now, random_number,
             mac_address(), memory, nullptr };
}

}   // namespace mesh
