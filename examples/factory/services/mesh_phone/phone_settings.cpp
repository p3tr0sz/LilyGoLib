#include "phone_settings.h"

namespace mesh_phone {

using mesh::FieldWriter;

enum Config : uint32_t { DEVICE = 1, POSITION = 2, LORA = 6 };
enum Module : uint32_t { RINGS_AND_LIGHTS = 3, PREPARED_MESSAGES = 7 };

/* A time zone that is missing would be written by the app, and it would believe that it was. The watch has none to tell: it only
 * knows what its clock shows. */
static void write_device(FieldWriter &fields)
{
    constexpr uint32_t ROLE = 1, SAYS_ITS_NAME_EVERY_S = 7, TIME_ZONE = 11;
    fields.varint(ROLE, CLIENT_MUTE);
    fields.varint(SAYS_ITS_NAME_EVERY_S, mesh::OwnName::SAID_EVERY_MS / 1000);
    fields.bytes(TIME_ZONE, "GMT0");
}

static void write_position(FieldWriter &fields)
{
    constexpr uint32_t GPS = 13, NOT_PRESENT = 2;
    fields.varint(GPS, NOT_PRESENT);
}

/* LongFast is preset 0, and mesh::RadioPlan has no other yet. */
static void write_lora(const mesh::RadioPlan &plan, FieldWriter &fields)
{
    constexpr uint32_t USES_PRESET = 1, REGION = 7, HOPS = 8, CAN_SEND = 9, POWER_DBM = 10, EU_868 = 3;
    fields.varint(USES_PRESET, 1);
    fields.varint(REGION, EU_868);
    fields.varint(HOPS, mesh::MeshSession::USUAL_HOPS);
    fields.varint(CAN_SEND, 1);
    fields.varint(POWER_DBM, static_cast<uint64_t>(plan.region.most_power_dbm));
}

static size_t write_kind(uint32_t kind, const uint8_t *bytes, size_t size, const Buffer &to)
{
    FieldWriter fields(to.bytes, to.room);
    fields.bytes(kind, { reinterpret_cast<const char *>(bytes), size });
    return fields.size();
}

size_t write_config(uint32_t kind, const mesh::RadioPlan &plan, const Buffer &to)
{
    uint8_t bytes[40];
    FieldWriter fields(bytes, sizeof(bytes));
    if (kind == DEVICE) write_device(fields);
    if (kind == POSITION) write_position(fields);
    if (kind == LORA) write_lora(plan, fields);
    return write_kind(kind, bytes, fields.size(), to);
}

bool has_module_config(uint32_t kind)
{
    return kind >= 1 && kind <= MODULE_KINDS && kind != RINGS_AND_LIGHTS && kind != PREPARED_MESSAGES;
}

size_t write_module_config(uint32_t kind, const Buffer &to)
{
    return write_kind(kind, nullptr, 0, to);
}

}   // namespace mesh_phone
