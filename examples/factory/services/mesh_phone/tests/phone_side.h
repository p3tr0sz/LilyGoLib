/**
 * @file  phone_side.h
 * @brief The phone for the tests: writes messages as the app does, and reads what the node says. Beside it a node with a fake radio.
 */
#pragma once

#include "services/mesh/tests/fake_mesh.h"
#include "services/mesh_phone/phone_session.h"
#include "tools/host_test.h"

#include <string>
#include <vector>

namespace mesh_phone {

inline constexpr mesh::NodeNumber ANNA = 0xa1b2c3d4, BEN = 0xb0b0b0b0;
inline constexpr uint32_t TEXT = 1, NODE_INFO = 4, ROUTING = 5;
inline constexpr uint32_t NOW_UTC = 1767139200 - 3600;     /* the fake watch shows an hour more */

inline std::string text_of(const uint8_t *bytes, size_t size) { return { reinterpret_cast<const char *>(bytes), size }; }

/* The first field with that number. Nothing: there is none, or the message is broken. */
inline std::optional<mesh::Field> field_in(std::string_view message, uint32_t number)
{
    std::optional<mesh::Field> found;
    mesh::FieldReader fields(message);
    for (mesh::Field field; fields.next(field);) {
        if (!found && field.number == number) found = field;
    }
    return fields.was_sound() ? found : std::nullopt;
}
inline uint64_t number_in(std::string_view message, uint32_t number)
{
    const auto field = field_in(message, number);
    return field ? field->value : 0;
}
inline std::string bytes_in(std::string_view message, uint32_t number)
{
    const auto field = field_in(message, number);
    return field ? std::string(field->bytes) : std::string();
}

/* One message from the node, taken apart. */
struct Said {
    explicit Said(std::string message) : whole(std::move(message)) {}
    bool is(Kind kind) const { return field_in(whole, static_cast<uint32_t>(kind)).has_value(); }
    std::string part(Kind kind) const { return bytes_in(whole, static_cast<uint32_t>(kind)); }

    std::string data() const { return bytes_in(part(Kind::Packet), 4); }
    uint64_t port() const { return number_in(data(), 1); }
    std::string payload() const { return bytes_in(data(), 2); }
    uint64_t answers() const { return number_in(data(), 6); }
    bool is_outcome(uint32_t id, RoutingError error) const
    {
        return port() == ROUTING && answers() == id && field_in(payload(), 3) && number_in(payload(), 3) == static_cast<uint32_t>(error);
    }

    std::string whole;
};

/* An empty one if there are not so many, so that only that test fails. */
inline Said at(const std::vector<Said> &said, size_t index) { return index < said.size() ? said[index] : Said(""); }

inline std::string packet_to(mesh::NodeNumber to, uint32_t id, const mesh::DataMessage &data, uint32_t channel = 0)
{
    uint8_t bytes[LONGEST_MESSAGE], packet[LONGEST_MESSAGE], message[LONGEST_MESSAGE];
    const std::string inner = text_of(bytes, mesh::write_data(data, bytes, sizeof(bytes)));
    mesh::FieldWriter fields(packet, sizeof(packet));
    fields.fixed32(2, to);
    fields.varint(3, channel);
    fields.bytes(4, inner);
    fields.fixed32(6, id);
    fields.varint(10, 1);
    mesh::FieldWriter whole(message, sizeof(message));
    whole.bytes(1, text_of(packet, fields.size()));
    return text_of(message, whole.size());
}
inline std::string text_to_all(uint32_t id, const char *text) { return packet_to(mesh::EVERYBODY, id, { TEXT, text, false, 0 }); }

inline std::string wants(uint32_t config_id)
{
    uint8_t bytes[16];
    mesh::FieldWriter fields(bytes, sizeof(bytes));
    fields.varint(3, config_id);
    return text_of(bytes, fields.size());
}
inline const std::string HEARTBEAT("\x3a\x02\x08\x05", 4), GOODBYE("\x20\x01", 2);

inline std::string number_field(uint32_t kind, uint64_t value)
{
    uint8_t bytes[16];
    mesh::FieldWriter fields(bytes, sizeof(bytes));
    fields.varint(kind, value);
    return text_of(bytes, fields.size());
}
inline std::string time_field(uint32_t value)
{
    uint8_t bytes[16];
    mesh::FieldWriter fields(bytes, sizeof(bytes));
    fields.fixed32(43, value);
    return text_of(bytes, fields.size());
}
inline std::string bytes_field(uint32_t kind, const std::string &value)
{
    std::vector<uint8_t> bytes(value.size() + 10);
    mesh::FieldWriter fields(bytes.data(), bytes.size());
    fields.bytes(kind, value);
    return text_of(bytes.data(), fields.size());
}

class FakeClock final : public PhoneClock {
public:
    uint32_t utc_of(int64_t shown) const override { return shown ? static_cast<uint32_t>(shown - 3600) : 0; }
    bool set(uint32_t utc) override
    {
        if (can_be_set) was_set_to = utc;
        return can_be_set;
    }
    uint32_t was_set_to = 0;
    bool can_be_set = true;
};

/* A node that is open, and a phone that can connect to it again and again. */
struct PhoneAndNode {
    PhoneAndNode() : node(mesh.open()) { connect(); }

    void connect() { session.emplace(PhoneParts{ *node, clock, mesh::mesh_test_clock }); }
    void write(const std::string &message)
    {
        EXPECT_TRUE(session->can_take());
        session->take(message);
    }
    std::vector<Said> read()
    {
        std::vector<Said> said;
        uint8_t bytes[LONGEST_MESSAGE];
        while (const size_t size = session->next(bytes)) said.emplace_back(text_of(bytes, size));
        return said;
    }
    /* As the app does it, up to where it calls itself connected. Returns what came after the nodes. */
    std::vector<Said> greet()
    {
        write(wants(ONLY_SETTINGS));
        read();
        write(wants(ONLY_NODES));
        std::vector<Said> said = read();
        while (!said.empty() && !said.front().is(Kind::EverythingSaid)) said.erase(said.begin());
        if (!said.empty()) said.erase(said.begin());
        return said;
    }
    /* Nobody else repeats them. */
    void write_on_the_watch(uint32_t first_id, int texts)
    {
        for (int i = 0; i < texts; i++) {
            node->send_text_as(first_id + i, 0, "From the watch");
            run(20000);
        }
    }
    std::vector<Said> ask(const std::string &admin, uint32_t id = 77)
    {
        write(packet_to(node->number(), id, { ADMIN_PORT, admin, false, 0 }));
        return read();
    }
    void hear(mesh::NodeNumber from, uint32_t id, const char *text, mesh::NodeNumber to = mesh::EVERYBODY)
    {
        mesh.radio.hear(mesh::packet_of(from, id, { TEXT, text, false, 0 }, to));
        mesh::run(*node, mesh::MeshSession::TICK_MS);
    }
    void run(uint32_t ms) { mesh::run(*node, ms); }

    /* The packet of this watch with that number. Empty: it was not on air. */
    std::vector<uint8_t> sent(uint32_t id) const
    {
        for (const auto &bytes : mesh.radio.sent) {
            if (mesh::read_header(bytes.data(), bytes.size())->id == id) return bytes;
        }
        return {};
    }
    void another_node_repeats(uint32_t id)
    {
        EXPECT_FALSE(sent(id).empty());
        mesh.radio.hear(sent(id));
        run(100);
    }

    mesh::FakeMesh mesh;
    std::unique_ptr<mesh::MeshSession> node;
    FakeClock clock;
    std::optional<PhoneSession> session;
};

}   // namespace mesh_phone
