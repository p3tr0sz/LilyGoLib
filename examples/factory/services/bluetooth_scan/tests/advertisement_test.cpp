#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  advertisement_test.cpp
 * @brief Host tests for reading advertisements, broken ones above all: the bytes come from strangers. Each test copies
 *        its bytes to the heap, so the address sanitizer sees one read too many.
 */
#include "tools/host_test.h"

#include "services/bluetooth_scan/advertisement.h"

#include <string>
#include <vector>

namespace {

typedef std::vector<uint8_t> Bytes;

std::string text(std::string_view view) { return std::string(view); }

std::string uuid_text(const BluetoothUuid &uuid)
{
    char buffer[BluetoothUuid::TEXT_SIZE];
    uuid.write_text(buffer);
    return buffer;
}

struct Read {
    explicit Read(const Bytes &from) : bytes(from), advertisement(bytes.data(), bytes.size()) {}

    bool finds_nothing() const
    {
        int8_t dbm;
        uint16_t appearance;
        return advertisement.name().empty() && advertisement.maker_data().empty() && !advertisement.find_tx_power(dbm)
               && !advertisement.find_appearance(appearance) && advertisement.service_count() == 0
               && uuid_text(advertisement.service(0)).empty();
    }

    Bytes bytes;
    Advertisement advertisement;
};

}   // namespace

TEST(advertisement_reads_every_field)
{
    const Read read({ 2, 0x01, 6, 4, 0x09, 'a', 'b', 'c', 2, 0x0A, 0xF4, 3, 0x19, 0x41, 0x03,
                      5, 0xFF, 0x4C, 0x00, 0x12, 0x02, 5, 0x03, 0xE0, 0xFE, 0x0F, 0x18 });
    EXPECT_EQ(text(read.advertisement.name()), "abc");
    int8_t dbm = 0;
    EXPECT_TRUE(read.advertisement.find_tx_power(dbm));
    EXPECT_EQ(dbm, -12);
    uint16_t appearance = 0;
    EXPECT_TRUE(read.advertisement.find_appearance(appearance));
    EXPECT_EQ(appearance, 0x0341);
    EXPECT_EQ(text(read.advertisement.maker_data()), std::string("\x4C\x00\x12\x02", 4));
    EXPECT_EQ(read.advertisement.service_count(), 2u);
    EXPECT_EQ(uuid_text(read.advertisement.service(0)), "0xfee0");
    EXPECT_EQ(uuid_text(read.advertisement.service(1)), "0x180f");
    EXPECT_EQ(uuid_text(read.advertisement.service(2)), "");
}

TEST(advertisement_without_bytes_has_nothing)
{
    EXPECT_TRUE(Read({}).finds_nothing());
    const Advertisement none(nullptr, 5);
    EXPECT_TRUE(none.name().empty());
    EXPECT_EQ(none.service_count(), 0u);
}

TEST(advertisement_takes_the_full_name_before_the_short_one)
{
    EXPECT_EQ(text(Read({ 2, 0x08, 'T', 3, 0x09, 'T', 'V' }).advertisement.name()), "TV");
    EXPECT_EQ(text(Read({ 3, 0x09, 'T', 'V', 2, 0x08, 'T' }).advertisement.name()), "TV");
    EXPECT_EQ(text(Read({ 2, 0x08, 'T' }).advertisement.name()), "T");
    EXPECT_EQ(text(Read({ 1, 0x09, 2, 0x08, 'T' }).advertisement.name()), "T");
}

TEST(advertisement_reads_on_after_the_zeros_that_fill_it_up)
{
    EXPECT_EQ(text(Read({ 2, 0x01, 6, 0, 0, 0, 0, 3, 0x09, 'o', 'k' }).advertisement.name()), "ok");
    EXPECT_TRUE(Read(Bytes(31, 0)).finds_nothing());
}

TEST(advertisement_stops_at_a_field_that_is_cut_off)
{
    EXPECT_TRUE(Read({ 5, 0x09, 'a', 'b', 'c' }).finds_nothing());
    EXPECT_TRUE(Read({ 255 }).finds_nothing());
    EXPECT_TRUE(Read({ 1 }).finds_nothing());
    const Read read({ 2, 0x0A, 4, 200, 0x09, 'a' });
    int8_t dbm = 0;
    EXPECT_TRUE(read.advertisement.find_tx_power(dbm));
    EXPECT_TRUE(read.advertisement.name().empty());
}

TEST(advertisement_ignores_fields_of_the_wrong_size)
{
    EXPECT_TRUE(Read({ 1, 0x0A, 2, 0x19, 0x41, 1, 0xFF, 2, 0x03, 0xE0, 3, 0x05, 1, 2, 4, 0x07, 1, 2, 3 }).finds_nothing());
    EXPECT_TRUE(Read({ 3, 0x0A, 1, 2, 4, 0x19, 1, 2, 3 }).finds_nothing());
}

TEST(advertisement_ignores_the_odd_byte_after_the_last_service)
{
    const Read read({ 4, 0x03, 0xE0, 0xFE, 0x55 });
    EXPECT_EQ(read.advertisement.service_count(), 1u);
    EXPECT_EQ(uuid_text(read.advertisement.service(1)), "");
}

TEST(advertisement_lists_services_of_several_fields_and_sizes_short_ones_first)
{
    Bytes bytes = { 17, 0x07 };
    for (int i = 0; i < 16; i++) bytes.push_back((uint8_t)i);
    for (int byte : { 5, 0x05, 0x01, 0x02, 0x03, 0x04, 3, 0x03, 0x0F, 0x18, 3, 0x02, 0x11, 0x11, 3, 0x03, 0x22, 0x22 }) {
        bytes.push_back((uint8_t)byte);
    }
    const Read read(bytes);
    EXPECT_EQ(read.advertisement.service_count(), 5u);
    EXPECT_EQ(uuid_text(read.advertisement.service(0)), "0x1111");
    EXPECT_EQ(uuid_text(read.advertisement.service(1)), "0x180f");
    EXPECT_EQ(uuid_text(read.advertisement.service(2)), "0x2222");
    EXPECT_EQ(uuid_text(read.advertisement.service(3)), "0x04030201");
    EXPECT_EQ(uuid_text(read.advertisement.service(4)), "0f0e0d0c-0b0a-0908-0706-050403020100");
}

TEST(advertisement_gives_a_name_with_any_bytes_as_it_is)
{
    const Read read({ 6, 0x09, 0xFF, 0x00, '"', 0xC3, 0x28 });
    EXPECT_EQ(text(read.advertisement.name()), std::string("\xFF\x00\"\xC3\x28", 5));
}

TEST(advertisement_reads_the_longest_field)
{
    Bytes bytes = { 255, 0x09 };
    bytes.insert(bytes.end(), 254, 'n');
    EXPECT_EQ(text(Read(bytes).advertisement.name()), std::string(254, 'n'));
}

/* Every pattern of three bytes, and many made-up ones: none may be read past its end. */
TEST(advertisement_never_reads_past_the_end)
{
    size_t found = 0;
    for (uint32_t bits = 0; bits < 1u << 16; bits++) {
        const Read read({ (uint8_t)bits, (uint8_t)(bits >> 8), 0x09 });
        if (!read.finds_nothing()) found++;
    }
    uint32_t random = 1;
    for (int round = 0; round < 20000; round++) {
        Bytes bytes(round % 63);
        for (uint8_t &byte : bytes) {
            random = random * 1103515245u + 12345u;
            byte = (uint8_t)((random >> 16) % ((random >> 8) & 1 ? 256 : 12));
        }
        const Read read(bytes);
        for (size_t i = 0; i < read.advertisement.service_count(); i++) uuid_text(read.advertisement.service(i));
        if (!read.finds_nothing()) found++;
    }
    EXPECT_TRUE(found > 0);
}
#endif
