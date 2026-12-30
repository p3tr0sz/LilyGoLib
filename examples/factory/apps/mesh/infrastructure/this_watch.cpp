#include "this_watch.h"

#include "hal_interface.h"
#include "mesh_files.h"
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

MeshParts this_watch(const AppMemory &memory)
{
    return { lora_radio(), settings_file(), history_file(), kept_values(), milliseconds_since_start, time_of_day_now, random_number,
             mac_address(), memory };
}

}   // namespace mesh
