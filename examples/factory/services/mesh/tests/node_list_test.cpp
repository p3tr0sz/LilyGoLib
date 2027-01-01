#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  node_list_test.cpp
 * @brief Which node goes when the list is full.
 */
#include "services/mesh/node_list.h"

#include "tools/host_test.h"

#include <vector>

using namespace mesh;

TEST(mesh_node_list_begins_with_the_one_heard_last)
{
    std::vector<Node> places(NodeList::MOST);
    NodeList nodes(places.data());
    EXPECT_EQ(nodes.count(), 0u);
    EXPECT_TRUE(nodes.by_age(0) == nullptr);
    for (const NodeNumber number : { 10, 20, 30, 10 }) nodes.heard(number);
    EXPECT_EQ(nodes.count(), 3u);
    EXPECT_EQ(nodes.by_age(0)->number, 10u);
    EXPECT_EQ(nodes.by_age(1)->number, 30u);
    EXPECT_EQ(nodes.by_age(2)->number, 20u);
    EXPECT_TRUE(nodes.by_age(3) == nullptr);
}

TEST(mesh_node_list_tells_the_ignored_from_the_others)
{
    std::vector<Node> places(NodeList::MOST);
    NodeList nodes(places.data());
    for (NodeNumber number = 1; number <= 40; number++) nodes.heard(number);
    nodes.ignore(3);
    nodes.ignore(1);
    NodeList::Listed listed;
    EXPECT_EQ(nodes.ignored(listed), 2u);
    EXPECT_TRUE(listed[0]->number == 3 && listed[1]->number == 1);
    EXPECT_EQ(nodes.listened_to(listed), 38u);
    EXPECT_TRUE(listed[0]->number == 40 && listed[37]->number == 2);
}

TEST(mesh_node_list_knows_what_it_was_told)
{
    std::vector<Node> places(NodeList::MOST);
    NodeList nodes(places.data());
    nodes.heard(10).snr_db = 5;
    EXPECT_EQ(nodes.heard(10).snr_db, 5);
    EXPECT_STREQ(nodes.find(10)->names.short_name, "000a");
    EXPECT_TRUE(nodes.find(11) == nullptr);
    EXPECT_TRUE(nodes.find(0) == nullptr);
}

TEST(mesh_full_node_list_drops_the_one_heard_longest_ago)
{
    std::vector<Node> places(NodeList::MOST);
    NodeList nodes(places.data());
    for (NodeNumber number = 1; number <= NodeList::MOST; number++) nodes.heard(number).snr_db = 1;
    nodes.heard(1);
    EXPECT_EQ(nodes.heard(1000).snr_db, 0);
    EXPECT_EQ(nodes.count(), NodeList::MOST);
    EXPECT_TRUE(nodes.find(1) != nullptr);
    EXPECT_TRUE(nodes.find(2) == nullptr);
}

TEST(mesh_full_node_list_keeps_the_nodes_with_a_name)
{
    std::vector<Node> places(NodeList::MOST);
    NodeList nodes(places.data());
    for (NodeNumber number = 1; number <= NodeList::MOST; number++) nodes.heard(number).has_said_names = true;
    for (NodeNumber number = 1000; number < 1200; number++) nodes.heard(number);
    EXPECT_TRUE(nodes.find(1) == nullptr);              /* one had to go for the first stranger */
    for (NodeNumber number = 2; number <= NodeList::MOST; number++) EXPECT_TRUE(nodes.find(number) != nullptr);
}

TEST(mesh_ignored_nodes_stay_in_a_full_list_and_leave_room_for_others)
{
    std::vector<Node> places(NodeList::MOST);
    NodeList nodes(places.data());
    EXPECT_FALSE(nodes.ignore(1));
    for (NodeNumber number = 1; number <= NodeList::MOST; number++) nodes.heard(number);
    for (NodeNumber number = 1; number <= NodeList::MOST_IGNORED; number++) EXPECT_TRUE(nodes.ignore(number));
    EXPECT_TRUE(nodes.ignore(1));
    EXPECT_FALSE(nodes.ignore(NodeList::MOST_IGNORED + 1));
    for (NodeNumber number = 1000; number < 1200; number++) nodes.heard(number).has_said_names = true;
    for (NodeNumber number = 1; number <= NodeList::MOST_IGNORED; number++) EXPECT_TRUE(nodes.is_ignored(number));
    nodes.listen_to(1);
    EXPECT_FALSE(nodes.is_ignored(1));
    EXPECT_FALSE(nodes.is_ignored(1199));
    EXPECT_FALSE(nodes.is_ignored(5000));
}

TEST(node_list_says_who_was_heard_after_an_order)
{
    std::array<Node, NodeList::MOST> places = {};
    NodeList nodes(places.data());
    EXPECT_TRUE(nodes.first_after(0) == nullptr);
    nodes.heard(100);
    nodes.heard(200);
    nodes.heard(100);
    EXPECT_EQ(nodes.first_after(0)->number, 200u);
    EXPECT_EQ(nodes.first_after(nodes.find(200)->order)->number, 100u);
    EXPECT_TRUE(nodes.first_after(nodes.last_order()) == nullptr);
}

#endif
