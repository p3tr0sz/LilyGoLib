#if defined(LIFECYCLE_HOST_TEST)
#include "phone_side.h"

using namespace mesh_phone;

TEST(admin_phone_sets_the_clock)
{
    PhoneAndNode both;
    const auto said = both.ask(time_field(NOW_UTC));
    EXPECT_EQ(both.clock.was_set_to, NOW_UTC);
    EXPECT_TRUE(said.size() == 1 && said[0].is_outcome(77, RoutingError::None));
}

TEST(admin_clock_that_was_never_set_is_refused)
{
    PhoneAndNode both;
    EXPECT_TRUE(both.ask(time_field(1000))[0].is_outcome(77, RoutingError::MakesNoSense));
    EXPECT_EQ(both.clock.was_set_to, 0u);
    both.clock.can_be_set = false;
    EXPECT_TRUE(both.ask(time_field(NOW_UTC))[0].is_outcome(77, RoutingError::NotAllowed));
}

TEST(admin_phone_changes_the_names)
{
    PhoneAndNode both;
    const auto said = both.ask(bytes_field(32, bytes_field(2, "A name that is too long for a node") + bytes_field(3, "PIA")));
    EXPECT_TRUE(std::string(both.node->names().short_name) == "PIA");
    EXPECT_TRUE(said.size() == 2 && said[0].is_outcome(77, RoutingError::None));
    EXPECT_TRUE(bytes_in(bytes_in(said[1].part(Kind::NodeInfo), 2), 2) == both.node->names().long_name);
}

TEST(admin_broken_names_change_nothing)
{
    PhoneAndNode both;
    const mesh::NodeNames before = both.node->names();
    EXPECT_TRUE(both.ask(bytes_field(32, "\x12\x50" "A"))[0].is_outcome(77, RoutingError::MakesNoSense));
    EXPECT_TRUE(both.node->names() == before);
}

TEST(admin_phone_ignores_a_node_and_listens_again)
{
    PhoneAndNode both;
    both.hear(ANNA, 5, "Hi");
    EXPECT_TRUE(both.ask(number_field(47, ANNA))[0].is_outcome(77, RoutingError::None));
    EXPECT_TRUE(both.node->nodes().is_ignored(ANNA));
    EXPECT_TRUE(both.ask(number_field(48, ANNA))[0].is_outcome(77, RoutingError::None));
    EXPECT_FALSE(both.node->nodes().is_ignored(ANNA));
}

TEST(admin_ignoring_the_same_node_again_does_not_write_the_file)
{
    PhoneAndNode both;
    both.hear(ANNA, 5, "Hi");
    both.ask(number_field(47, ANNA));
    const int writes = both.mesh.history_file.writes;
    EXPECT_TRUE(both.ask(number_field(47, ANNA))[0].is_outcome(77, RoutingError::None));
    EXPECT_EQ(both.mesh.history_file.writes, writes);
}

TEST(admin_node_that_cannot_be_ignored_is_told_as_it_is)
{
    PhoneAndNode both;
    EXPECT_TRUE(both.ask(number_field(47, ANNA))[0].is_outcome(77, RoutingError::MakesNoSense));
    both.hear(0xa1, 5, "Hi");
    EXPECT_TRUE(both.ask(number_field(47, 0x1000000a1ull))[0].is_outcome(77, RoutingError::MakesNoSense));
    EXPECT_FALSE(both.node->nodes().is_ignored(0xa1));
    for (uint32_t i = 0; i <= mesh::NodeList::MOST_IGNORED; i++) {
        both.hear(1000 + i, 5, "Hi");
        if (i < mesh::NodeList::MOST_IGNORED) both.node->ignore(1000 + i);
    }
    const auto said = both.ask(number_field(47, 1000 + mesh::NodeList::MOST_IGNORED));
    EXPECT_TRUE(said.size() == 2 && said[0].is_outcome(77, RoutingError::TooMany));
    EXPECT_FALSE(field_in(said[1].part(Kind::NodeInfo), 11));
}

TEST(admin_refused_setting_is_told_as_it_is)
{
    PhoneAndNode both;
    const auto said = both.ask(bytes_field(34, bytes_field(6, number_field(7, 1))));
    EXPECT_TRUE(said.size() == 2 && said[0].is_outcome(77, RoutingError::NotAllowed));
    EXPECT_EQ(number_in(bytes_in(said[1].part(Kind::Config), 6), 7), 3u);
}

TEST(admin_refused_channel_is_told_as_it_is)
{
    PhoneAndNode both;
    const auto said = both.ask(bytes_field(33, number_field(1, 2) + number_field(3, 2)));
    EXPECT_TRUE(said.size() == 2 && said[0].is_outcome(77, RoutingError::NotAllowed));
    EXPECT_EQ(number_in(said[1].part(Kind::Channel), 1), 2u);
    EXPECT_FALSE(field_in(said[1].part(Kind::Channel), 3));
    EXPECT_EQ(both.ask(bytes_field(33, number_field(1, 99))).size(), size_t{ 1 });
}

TEST(admin_restart_and_reset_are_refused)
{
    PhoneAndNode both;
    for (const uint32_t kind : { 22u, 38u, 94u, 97u, 98u, 99u, 100u }) {
        const auto said = both.ask(number_field(kind, 1));
        EXPECT_TRUE(said.size() == 1 && said[0].is_outcome(77, RoutingError::NotAllowed));
    }
}

TEST(admin_questions_are_answered)
{
    PhoneAndNode both;
    EXPECT_TRUE(field_in(both.ask(number_field(1, 1))[0].payload(), 2));
    EXPECT_TRUE(field_in(both.ask(number_field(3, 1))[0].payload(), 4));
    EXPECT_TRUE(field_in(bytes_in(both.ask(number_field(5, 5))[0].payload(), 6), 6));
    EXPECT_TRUE(field_in(bytes_in(both.ask(number_field(7, 5))[0].payload(), 8), 6));
    EXPECT_TRUE(field_in(both.ask(number_field(12, 1))[0].payload(), 13));
}

TEST(admin_question_for_what_is_not_there_is_refused)
{
    PhoneAndNode both;
    for (const auto &question : { number_field(1, 0), number_field(1, 9), number_field(5, 10), number_field(5, 1ull << 32), number_field(7, 2), number_field(10, 1) }) {
        EXPECT_TRUE(both.ask(question)[0].is_outcome(77, RoutingError::NotAllowed));
    }
}

TEST(admin_changes_may_be_put_together)
{
    PhoneAndNode both;
    EXPECT_TRUE(both.ask(number_field(64, 1))[0].is_outcome(77, RoutingError::None));
    EXPECT_TRUE(both.ask(number_field(65, 1))[0].is_outcome(77, RoutingError::None));
}

TEST(admin_name_that_is_missing_stays)
{
    PhoneAndNode both;
    both.node->rename("Anna's watch", "ANNA");
    both.ask(bytes_field(32, bytes_field(2, "New")));
    EXPECT_TRUE(std::string(both.node->names().long_name) == "New" && std::string(both.node->names().short_name) == "ANNA");
    for (const auto &nothing : { bytes_field(32, ""), number_field(32, 5) }) {
        EXPECT_TRUE(both.ask(nothing)[0].is_outcome(77, RoutingError::MakesNoSense));
        EXPECT_TRUE(std::string(both.node->names().long_name) == "New");
    }
}

TEST(admin_who_is_ignored_is_saved_once_within_a_minute)
{
    PhoneAndNode both;
    both.hear(ANNA, 5, "Hi");
    both.run(mesh::History::SAVED_EVERY_MS);
    const int writes = both.mesh.history_file.writes;
    for (int i = 0; i < 10; i++) {
        both.ask(number_field(47, ANNA));
        both.ask(number_field(48, ANNA));
    }
    both.ask(number_field(47, ANNA));
    EXPECT_EQ(both.mesh.history_file.writes, writes);
    both.run(mesh::History::SAVED_EVERY_MS);
    EXPECT_EQ(both.mesh.history_file.writes, writes + 1);
}

TEST(admin_refused_favourite_is_told_as_it_is)
{
    PhoneAndNode both;
    both.hear(ANNA, 5, "Hi");
    const auto said = both.ask(number_field(39, ANNA));
    EXPECT_TRUE(said.size() == 2 && said[0].is_outcome(77, RoutingError::NotAllowed));
    EXPECT_EQ(number_in(said[1].part(Kind::NodeInfo), 1), ANNA);
}

#endif
