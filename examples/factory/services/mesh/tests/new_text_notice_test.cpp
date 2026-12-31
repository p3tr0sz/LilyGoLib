#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  new_text_notice_test.cpp
 * @brief What a person is told of who does not look at the app.
 */
#include "services/mesh/new_text_notice.h"

#include "tools/host_test.h"

#include <string>
#include <vector>

using namespace mesh;

namespace {

bool s_has_room, s_can_show;
uint32_t s_now_ms;
std::vector<std::string> s_shown;

bool show(const char *title, const char *text)
{
    if (s_can_show) s_shown.push_back(std::string(title) + "|" + text);
    return s_can_show;
}

NewTextNotice begin()
{
    s_has_room = s_can_show = true;
    s_now_ms = 1000;
    s_shown.clear();
    return NewTextNotice({ [] { return s_has_room; }, show, [] { return s_now_ms; } });
}

void hear(NewTextNotice &notice, const char *text, const char *name = "Anna")
{
    notice.heard(Conversation::message(PUBLIC_CHANNEL, 1, 1, 0, Delivery::Heard, text), names_from(name, "A", 1));
}

}   // namespace

TEST(mesh_notice_says_who_wrote_what_once)
{
    NewTextNotice notice = begin();
    notice.poll();
    hear(notice, "Hello");
    EXPECT_TRUE(s_shown.empty() && notice.can_be_shown());
    notice.poll();
    notice.poll();
    EXPECT_TRUE(s_shown == std::vector<std::string>{ "Anna|Hello" });
}

TEST(mesh_notice_waits_while_another_message_is_shown_and_then_counts)
{
    NewTextNotice notice = begin();
    s_has_room = false;
    hear(notice, "One");
    hear(notice, "Two", "Ben");
    EXPECT_FALSE(notice.can_be_shown());
    notice.poll();
    EXPECT_TRUE(s_shown.empty());
    s_has_room = true;
    notice.poll();
    EXPECT_TRUE(s_shown == std::vector<std::string>{ "2 new messages|Ben: Two" });
}

TEST(mesh_notice_of_what_was_seen_is_not_given)
{
    NewTextNotice notice = begin();
    hear(notice, "Hello");
    notice.seen();
    notice.poll();
    EXPECT_TRUE(s_shown.empty() && !notice.can_be_shown());
}

TEST(mesh_notice_that_could_not_be_shown_is_tried_again_later)
{
    NewTextNotice notice = begin();
    s_can_show = false;
    hear(notice, "Hello");
    notice.poll();
    s_can_show = true;
    notice.poll();
    EXPECT_TRUE(s_shown.empty());
    s_now_ms += NewTextNotice::TRY_AGAIN_MS;
    notice.poll();
    EXPECT_EQ(s_shown.size(), 1u);
}

TEST(mesh_notice_has_room_for_the_longest_text)
{
    NewTextNotice notice = begin();
    const std::string text(LONGEST_TEXT, 'x'), name(LONGEST_OWN_LONG_NAME, 'y');
    for (int i = 0; i < 2; i++) hear(notice, text.c_str(), name.c_str());
    notice.poll();
    EXPECT_EQ(s_shown[0], "2 new messages|" + name + ": " + text);
}
#endif
