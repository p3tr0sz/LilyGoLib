#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  data_message_test.cpp
 * @brief The message in a packet, with one that the Meshtastic firmware uses in its own tests.
 */
#include "apps/mesh/domain/data_message.h"

#include "hex.h"
#include "tools/host_test.h"

using namespace mesh;

static std::vector<uint8_t> written(const DataMessage &message)
{
    std::vector<uint8_t> buffer(239);
    buffer.resize(write_data(message, buffer.data(), buffer.size()));
    return buffer;
}

TEST(mesh_data_of_a_text_is_as_other_nodes_write_it)
{
    EXPECT_TRUE(written({ 1, "test", false, 0 }) == bytes_of("08011204746573744800"));
}

TEST(mesh_data_comes_back_as_it_was_written)
{
    const std::vector<uint8_t> bytes = written({ 4, "abc", true, 1 });
    const std::optional<DataMessage> message = read_data(view_of(bytes));
    EXPECT_TRUE(message && message->port == 4 && message->payload == "abc" && message->wants_response && message->emoji == 1);
    EXPECT_TRUE(message && message->has_permissions);
}

TEST(mesh_data_says_which_packet_it_answers)
{
    DataMessage answer = { 5, "x", false, 0 };
    answer.answer_to = 0x01020304;
    const std::vector<uint8_t> bytes = written(answer);
    const std::optional<DataMessage> message = read_data(view_of(bytes));
    EXPECT_TRUE(message && message->answer_to == 0x01020304);
}

TEST(mesh_data_wants_a_response_when_either_place_says_so)
{
    for (const char *hex : { "08041801", "08044802" }) {
        const std::vector<uint8_t> bytes = bytes_of(hex);
        const std::optional<DataMessage> message = read_data(view_of(bytes));
        EXPECT_TRUE(message && message->wants_response);
    }
}

TEST(mesh_data_without_a_port_or_cut_off_is_none)
{
    for (const char *hex : { "", "1201aa", "0800", "0801120474", "08011204746573744a" }) {
        const std::vector<uint8_t> bytes = bytes_of(hex);
        EXPECT_FALSE(read_data(view_of(bytes)).has_value());
    }
}

TEST(mesh_data_that_does_not_fit_is_not_written)
{
    uint8_t buffer[9];
    EXPECT_EQ(write_data({ 1, "test", false, 0 }, buffer, sizeof(buffer)), 0u);
}
#endif
