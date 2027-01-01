#if defined(LIFECYCLE_HOST_TEST)
#include "phone_side.h"
#include "services/mesh_phone/phone_settings.h"

using namespace mesh_phone;

static size_t count(const std::vector<Said> &said, Kind kind)
{
    size_t count = 0;
    for (const Said &one : said) count += one.is(kind);
    return count;
}

TEST(everything_settings_come_in_the_order_of_the_app)
{
    PhoneAndNode both;
    both.hear(ANNA, 5, "Hi");
    both.write(wants(ONLY_SETTINGS));
    const auto said = both.read();
    EXPECT_TRUE(said.size() > 4);
    EXPECT_TRUE(said[0].is(Kind::MyInfo));
    EXPECT_EQ(number_in(said[0].part(Kind::MyInfo), 15), 2u);
    EXPECT_TRUE(said[1].is(Kind::NodeInfo));
    EXPECT_TRUE(said[2].is(Kind::Metadata));
    EXPECT_TRUE(said[3].is(Kind::Channel));
    EXPECT_EQ(count(said, Kind::Channel), mesh::MOST_CHANNELS);
    EXPECT_EQ(count(said, Kind::Config), size_t{ CONFIG_KINDS });
    EXPECT_EQ(count(said, Kind::ModuleConfig), size_t{ MODULE_KINDS - 2 });
    EXPECT_EQ(count(said, Kind::NodeInfo), size_t{ 1 });
    EXPECT_EQ(number_in(said.back().whole, 7), ONLY_SETTINGS);
}

TEST(everything_nodes_begin_with_the_own_one)
{
    PhoneAndNode both;
    both.hear(ANNA, 5, "Hi");
    both.hear(BEN, 6, "Hi");
    both.write(wants(ONLY_NODES));
    const auto said = both.read();
    EXPECT_TRUE(said.size() >= 4);
    EXPECT_EQ(number_in(said[0].part(Kind::NodeInfo), 1), both.node->number());
    EXPECT_EQ(number_in(said[1].part(Kind::NodeInfo), 1), ANNA);
    EXPECT_EQ(number_in(said[2].part(Kind::NodeInfo), 1), BEN);
    EXPECT_EQ(number_in(said[3].whole, 7), ONLY_NODES);
}

TEST(everything_any_other_number_means_all)
{
    PhoneAndNode both;
    both.hear(ANNA, 5, "Hi");
    both.write(wants(1234));
    const auto said = both.read();
    EXPECT_EQ(count(said, Kind::MyInfo), size_t{ 1 });
    EXPECT_EQ(count(said, Kind::NodeInfo), size_t{ 2 });
    EXPECT_EQ(count(said, Kind::EverythingSaid), size_t{ 1 });
}

TEST(everything_begins_anew_when_it_is_asked_again)
{
    PhoneAndNode both;
    uint8_t bytes[LONGEST_MESSAGE];
    both.write(wants(ONLY_SETTINGS));
    for (int i = 0; i < 5; i++) both.session->next(bytes);
    both.write(wants(ONLY_SETTINGS));
    const auto said = both.read();
    EXPECT_TRUE(said[0].is(Kind::MyInfo));
    EXPECT_EQ(count(said, Kind::EverythingSaid), size_t{ 1 });
}

TEST(everything_ends_also_when_nodes_are_heard_all_the_time)
{
    PhoneAndNode both;
    both.hear(ANNA, 5, "Hi");
    both.hear(BEN, 6, "Hi");
    both.write(wants(ONLY_NODES));
    uint8_t bytes[LONGEST_MESSAGE];
    bool has_ended = false;
    for (uint32_t i = 0; i < 10 && !has_ended; i++) {
        both.hear(i % 2 ? ANNA : BEN, 100 + i, "Again");
        has_ended = Said(text_of(bytes, both.session->next(bytes))).is(Kind::EverythingSaid);
    }
    EXPECT_TRUE(has_ended);
}

TEST(everything_tells_of_a_full_list)
{
    PhoneAndNode both;
    for (uint32_t i = 0; i < mesh::NodeList::MOST + 5; i++) both.hear(1000 + i, 5, "Hi");
    both.write(wants(ONLY_NODES));
    size_t nodes = 0;
    for (const Said &one : both.read()) {
        if (one.is(Kind::EverythingSaid)) break;
        nodes += one.is(Kind::NodeInfo);
    }
    EXPECT_EQ(nodes, mesh::NodeList::MOST + 1);
}

#endif
