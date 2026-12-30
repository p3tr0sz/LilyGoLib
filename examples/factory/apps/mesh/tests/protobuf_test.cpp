#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  protobuf_test.cpp
 * @brief Fields that are cut off, too long or of a kind nobody uses: they come over the radio.
 */
#include "apps/mesh/domain/protobuf.h"

#include "hex.h"
#include "tools/host_test.h"

using namespace mesh;

static int fields_in(const std::string &hex, bool &was_sound)
{
    const std::vector<uint8_t> bytes = bytes_of(hex);
    FieldReader reader(view_of(bytes));
    int count = 0;
    for (Field field; reader.next(field);) count++;
    was_sound = reader.was_sound();
    return count;
}

static bool is_sound(const std::string &hex)
{
    bool was_sound;
    fields_in(hex, was_sound);
    return was_sound;
}

TEST(mesh_protobuf_reads_each_kind_of_field)
{
    const std::vector<uint8_t> bytes = bytes_of("08ac02" "1203616263" "1d78563412" "210807060504030201");
    FieldReader reader(view_of(bytes));
    Field field;
    EXPECT_TRUE(reader.next(field) && field.is(1, WireType::Varint));
    EXPECT_EQ(field.value, 300u);
    EXPECT_TRUE(reader.next(field) && field.is(2, WireType::Bytes));
    EXPECT_TRUE(field.bytes == "abc");
    EXPECT_TRUE(reader.next(field) && field.is(3, WireType::Fixed32));
    EXPECT_EQ(field.value, 0x12345678u);
    EXPECT_TRUE(reader.next(field) && field.is(4, WireType::Fixed64));
    EXPECT_EQ(field.value, 0x0102030405060708u);
    EXPECT_FALSE(reader.next(field));
    EXPECT_TRUE(reader.was_sound());
}

TEST(mesh_protobuf_notices_what_is_damaged)
{
    EXPECT_TRUE(is_sound(""));
    for (const char *hex : { "08", "0880", "08ffffffffffffffffffffff01", "12", "1205616263", "12ffffffffffffffffff01", "1d785634",
                             "2108070605040302", "0b", "0c", "0e", "0f", "0001", "ff" }) {
        EXPECT_FALSE(is_sound(hex));
    }
}

TEST(mesh_protobuf_writes_what_it_can_read)
{
    std::vector<uint8_t> buffer(32);
    FieldWriter writer(buffer.data(), buffer.size());
    writer.varint(1, 300);
    writer.bytes(2, "abc");
    writer.fixed32(3, 0x12345678);
    buffer.resize(writer.size());
    EXPECT_TRUE(buffer == bytes_of("08ac02" "1203616263" "1d78563412"));
}

TEST(mesh_protobuf_without_enough_room_writes_nothing_past_the_end)
{
    for (size_t room = 0; room < 13; room++) {
        std::vector<uint8_t> buffer(room);
        FieldWriter writer(buffer.data(), room);
        writer.varint(1, 300);
        writer.bytes(2, "abc");
        writer.fixed32(3, 1);
        EXPECT_EQ(writer.size(), 0u);
    }
}
#endif
