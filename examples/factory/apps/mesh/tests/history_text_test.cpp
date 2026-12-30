#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  history_text_test.cpp
 * @brief The file with nodes and messages, whole and damaged.
 */
#include "apps/mesh/application/history_text.h"

#include "tools/host_test.h"

#include <vector>

using namespace mesh;

namespace {

struct Lists {
    std::vector<Node> node_places{ NodeList::MOST };
    std::vector<Message> message_places{ Conversation::MOST };
    NodeList nodes{ node_places.data() };
    Conversation messages{ message_places.data() };

    std::string text() const { return history_text(nodes, messages); }
};

}   // namespace

static const char TEXT[] = "node\t0000000b\t0\t-120\t-7\t-1\t0\t000b\tWatch 000b\n"
                           "node\t0000000a\t1767139200\t-87\t6\t0\t1\tANNA\tAnna's node\n"
                           "message\t0000000a\t0badcafe\t1767139200\t0\tHello\n"
                           "message\t0000000c\t00000001\t0\t3\tHi!\n"
                           "message\t0000000c\t00000002\t0\t5\tYou?\n";

TEST(mesh_history_comes_back_as_it_was_written)
{
    Lists lists;
    read_history(TEXT, lists.nodes, lists.messages);
    EXPECT_EQ(lists.text(), TEXT);
    EXPECT_EQ(lists.nodes.by_age(0)->number, 10u);
    EXPECT_FALSE(lists.nodes.by_age(1)->hops.has_value());
    EXPECT_EQ(lists.messages.newest(0).from, 12u);
}

TEST(mesh_history_does_not_send_what_was_still_waiting)
{
    Lists lists;
    read_history("message\t0000000c\t00000001\t0\t1\tHi!\n", lists.nodes, lists.messages);
    EXPECT_TRUE(lists.messages.count() == 1 && lists.messages.newest(0).delivery == Delivery::NotSent);
}

TEST(mesh_history_that_is_cut_off_anywhere_keeps_its_whole_lines)
{
    const std::string whole = TEXT;
    for (size_t size = 0; size < whole.size(); size++) {
        Lists lists;
        read_history(whole.substr(0, size), lists.nodes, lists.messages);
        const size_t end = whole.rfind('\n', size ? size - 1 : 0);
        EXPECT_EQ(lists.text(), size == 0 || end == std::string::npos ? "" : whole.substr(0, end + 1));
    }
}

TEST(mesh_history_passes_over_lines_without_sense)
{
    Lists lists;
    read_history("\n\t\t\t\t\t\t\t\t\t\nnode\t0\t0\t0\t0\t0\t0\ta\tb\nnode\tffffffff\t0\t0\t0\t0\t0\ta\tb\nnode\tx\n"
                 "message\t0000000c\t1\t0\t6\tHi!\nmessage\t0000000c\t1\t0\t-1\tHi!\nmessage\t0\t1\t0\t0\tHi!\n",
                 lists.nodes, lists.messages);
    EXPECT_EQ(lists.text(), "");
}

TEST(mesh_history_text_knows_who_is_ignored)
{
    std::vector<Node> places(NodeList::MOST), again(NodeList::MOST);
    std::vector<Message> none(Conversation::MOST);
    NodeList nodes(places.data()), read(again.data());
    Conversation messages(none.data());
    nodes.heard(10).has_said_names = true;
    nodes.heard(11);
    nodes.heard(12);
    nodes.ignore(10);
    nodes.ignore(11);
    read_history(history_text(nodes, messages), read, messages);
    EXPECT_TRUE(read.is_ignored(10) && read.find(10)->has_said_names);
    EXPECT_TRUE(read.is_ignored(11) && !read.find(11)->has_said_names);
    EXPECT_FALSE(read.is_ignored(12));
}
#endif
