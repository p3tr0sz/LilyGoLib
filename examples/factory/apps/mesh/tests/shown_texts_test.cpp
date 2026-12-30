#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  shown_texts_test.cpp
 * @brief The words of the lists and pages.
 */
#include "apps/mesh/application/shown_texts.h"

#include "tools/host_test.h"

#include <string>

using namespace mesh;

static constexpr int64_t DAY_S = 24 * 60 * 60, NOON = 20000 * DAY_S + DAY_S / 2, HALF_PAST_TWO = NOON + 9000;

static std::string time_shown(int64_t at, TimeOfDay now)
{
    return message_details(Conversation::message(1, 1, at, Delivery::Heard, "x"), names_by_number(1), now)[1].value;
}

TEST(mesh_time_is_that_of_today_or_the_days_since)
{
    EXPECT_EQ(time_shown(HALF_PAST_TWO, HALF_PAST_TWO + 60), "14:30");
    EXPECT_EQ(time_shown(HALF_PAST_TWO, HALF_PAST_TWO + DAY_S / 2), "yesterday");
    EXPECT_EQ(time_shown(HALF_PAST_TWO, HALF_PAST_TWO + 2 * DAY_S), "2 days ago");
    EXPECT_EQ(time_shown(1, HALF_PAST_TWO), "long ago");
    EXPECT_EQ(time_shown(HALF_PAST_TWO, std::nullopt), "14:30");
    EXPECT_EQ(time_shown(HALF_PAST_TWO, NOON - 5 * DAY_S), "14:30");      /* the clock was set back */
    EXPECT_EQ(time_shown(0, NOON), "time not known");
}

TEST(mesh_message_row_says_who_and_what_became_of_it)
{
    const NodeNames anna = names_from("Anna's node", "ANNA", 1);
    RowTexts row = message_row(Conversation::message(1, 1, HALF_PAST_TWO, Delivery::Heard, "Hello"), anna, HALF_PAST_TWO);
    EXPECT_STREQ(row.title, "Hello");
    EXPECT_STREQ(row.detail, "ANNA \xC2\xB7 14:30");
    EXPECT_STREQ(row.value, "");
    row = message_row(Conversation::message(1, 1, HALF_PAST_TWO, Delivery::NotSent, "Hello"), anna, HALF_PAST_TWO);
    EXPECT_STREQ(row.detail, "You \xC2\xB7 14:30");
    EXPECT_STREQ(row.value, "Not sent");
    row = message_row(Conversation::message(1, 1, HALF_PAST_TWO, Delivery::HeardAlone, "Psst"), anna, HALF_PAST_TWO);
    EXPECT_STREQ(row.detail, "ANNA \xC2\xB7 14:30");
    EXPECT_STREQ(row.value, "To you");
}

TEST(mesh_node_row_says_how_far_away_it_is)
{
    Node node = {};
    node.names = names_from("Anna's node", "ANNA", 1);
    node.rssi_dbm = -87;
    node.heard_at = HALF_PAST_TWO;
    EXPECT_EQ(std::string(node_row(node, NOON).detail), "hops not known \xC2\xB7 14:30");
    node.hops = 0;
    EXPECT_EQ(std::string(node_row(node, NOON).detail), "direct \xC2\xB7 14:30");
    node.hops = 1;
    EXPECT_EQ(std::string(node_row(node, NOON).detail), "1 hop \xC2\xB7 14:30");
    node.hops = 7;
    EXPECT_EQ(std::string(node_row(node, NOON).detail), "7 hops \xC2\xB7 14:30");
    EXPECT_EQ(std::string(node_row(node, NOON).title), "Anna's node");
    EXPECT_EQ(std::string(node_row(node, NOON).value), "-87 dBm");
}

TEST(mesh_node_details_name_everything_known)
{
    Node node = {};
    node.number = 0xa1b2c3d4;
    node.names = names_by_number(node.number);
    node.snr_db = -12;
    const auto details = node_details(node, NOON);
    EXPECT_STREQ(details[0].value, "c3d4");
    EXPECT_STREQ(details[1].value, "!a1b2c3d4");
    EXPECT_STREQ(details[3].value, "-12 dB");
}

TEST(mesh_reception_goes_by_the_noise)
{
    Node node = {};
    node.snr_db = -7;
    EXPECT_TRUE(reception_of(node) == Reception::Good);
    node.snr_db = -13;
    EXPECT_TRUE(reception_of(node) == Reception::Fair);
    node.snr_db = -14;
    EXPECT_TRUE(reception_of(node) == Reception::Weak);
}

TEST(mesh_row_of_an_ignored_node_says_so)
{
    Node node = {};
    node.is_ignored = true;
    const RowTexts row = node_row(node, std::nullopt);
    EXPECT_STREQ(row.value, "Ignored");
}
#endif
