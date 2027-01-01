#if defined(LIFECYCLE_HOST_TEST)
#include "phone_side.h"

using namespace mesh_phone;

TEST(from_phone_reads_a_text)
{
    const std::string message = text_to_all(42, "Hi");
    const auto read = read_from_phone(message);
    EXPECT_TRUE(read && read->wish == Wish::Packet);
    EXPECT_TRUE(read && read->packet.id == 42 && read->packet.to == mesh::EVERYBODY && read->packet.channel == 0);
    EXPECT_TRUE(read && read->packet.data && read->packet.data->payload == "Hi");
}

TEST(from_phone_reads_the_other_wishes)
{
    EXPECT_TRUE(read_from_phone(wants(69420))->config_id == 69420);
    EXPECT_TRUE(read_from_phone(HEARTBEAT)->wish == Wish::Heartbeat);
    EXPECT_TRUE(read_from_phone(GOODBYE)->wish == Wish::Goodbye);
}

TEST(from_phone_knows_an_empty_heartbeat)
{
    EXPECT_TRUE(read_from_phone(std::string_view("\x3a\x00", 2))->wish == Wish::Heartbeat);
}

TEST(from_phone_passes_over_what_it_does_not_know)
{
    EXPECT_TRUE(read_from_phone(bytes_field(5, "file"))->wish == Wish::Unknown);
    EXPECT_TRUE(read_from_phone("")->wish == Wish::Unknown);
}

TEST(from_phone_has_no_data_of_a_hidden_packet)
{
    const auto read = read_from_phone(bytes_field(1, bytes_field(5, "hidden")));
    EXPECT_TRUE(read && read->wish == Wish::Packet && !read->packet.data);
}

TEST(from_phone_refuses_every_message_that_was_cut_off)
{
    const std::string message = text_to_all(42, "A longer text");
    for (size_t size = 1; size < message.size(); size++) EXPECT_FALSE(read_from_phone(std::string_view(message).substr(0, size)));
}

TEST(from_phone_survives_any_changed_byte)
{
    const std::string message = text_to_all(42, "A longer text");
    for (size_t place = 0; place < message.size(); place++) {
        for (int value = 0; value < 256; value++) {
            std::string changed = message;
            changed[place] = static_cast<char>(value);
            const auto read = read_from_phone(changed);
            if (read && read->packet.data) EXPECT_TRUE(read->packet.data->payload.size() < changed.size());
        }
    }
}

TEST(read_admin_passes_over_the_passkey)
{
    const std::string admin = number_field(47, 5) + bytes_field(101, "key");
    const auto wish = read_admin(admin);
    EXPECT_TRUE(wish && wish->kind == 47 && wish->value == 5);
}

TEST(read_admin_has_no_kind_when_it_is_empty)
{
    EXPECT_TRUE(read_admin("")->kind == 0);
    EXPECT_FALSE(read_admin("\xff"));
}

#endif
