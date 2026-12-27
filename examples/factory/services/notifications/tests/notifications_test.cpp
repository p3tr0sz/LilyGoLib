#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  notifications_test.cpp
 * @brief Host tests for Notifications: the list, replacing, what is left behind when a step fails, and two threads.
 */
#include "tools/host_test.h"

#include "core/memory/tests/allocation_control.h"
#include "services/notifications/notifications.h"

#include <atomic>
#include <new>
#include <optional>
#include <thread>
#include <vector>

namespace {

struct Desktop final : NotificationDesktop {
    bool json_fails = false;
    bool publish_fails = false;
    std::vector<std::string> published;

    std::string to_json(const Notification &n) override
    {
        if (json_fails) throw std::bad_alloc();
        return "<" + n.id + ":" + n.title + ">";
    }
    void publish(const Notification &, const std::string &json) override
    {
        if (publish_fails) throw std::bad_alloc();
        published.push_back(json);
    }
};

std::vector<std::string> s_shown;
bool s_show_fails = false;

void show(const Notification &n)
{
    if (s_show_fails) throw std::bad_alloc();
    s_shown.push_back(n.title);
}

std::optional<NoMemory> s_none;

void show_with_the_last_memory(const Notification &n)
{
    show(n);
    s_none.emplace();
}

struct Bench {
    Desktop desktop;
    Notifications notifications{desktop};

    Bench() { s_shown.clear(); }
    std::string raise(const char *title, const char *id = "", Notifications::Show how = show)
    {
        Notification n;
        n.id = id;
        n.title = title;
        return notifications.raise(n, how);
    }
    /* true: it threw std::bad_alloc, which the caller takes for "nobody was told". */
    bool raise_fails(const char *title, const char *id = "", Notifications::Show how = show)
    {
        try {
            raise(title, id, how);
        } catch (const std::bad_alloc &) {
            return true;
        }
        return false;
    }
};

}  // namespace

TEST(notification_is_shown_kept_and_published)
{
    Bench b;
    EXPECT_EQ(b.notifications.list_json(), "[]");
    EXPECT_EQ(b.raise("Hello"), "n1");
    EXPECT_EQ(b.notifications.list_json(), "[<n1:Hello>]");
    EXPECT_TRUE(s_shown == std::vector<std::string>{"Hello"});
    EXPECT_TRUE(b.desktop.published == std::vector<std::string>{"<n1:Hello>"});
}

TEST(notifications_are_listed_newest_first)
{
    Bench b;
    b.raise("One");
    b.raise("Two");
    EXPECT_EQ(b.notifications.list_json(), "[<n2:Two>,<n1:One>]");
}

TEST(notification_with_a_known_id_replaces_the_earlier_one)
{
    Bench b;
    EXPECT_EQ(b.raise("Old", "mail"), "mail");
    b.raise("Other");
    b.raise("New", "mail");
    EXPECT_EQ(b.notifications.list_json(), "[<mail:New>,<n1:Other>]");
    EXPECT_EQ(s_shown.size(), 3u);
}

TEST(notification_that_was_taken_back_leaves_the_list_and_no_other_does)
{
    Bench b;
    b.raise("Missed", "alarm-1");
    b.raise("Other", "alarm-10");
    b.notifications.take_back("alarm-1");
    b.notifications.take_back("alarm-1");
    b.notifications.take_back("");
    EXPECT_EQ(b.notifications.list_json(), "[<alarm-10:Other>]");
    b.raise("Missed again", "alarm-1");
    EXPECT_EQ(b.notifications.list_json(), "[<alarm-1:Missed again>,<alarm-10:Other>]");
}

TEST(notifications_beyond_the_last_twenty_are_forgotten)
{
    Bench b;
    for (size_t i = 0; i < Notifications::kKept; i++) b.raise("x");
    EXPECT_TRUE(b.notifications.list_json().find("<n1:x>") != std::string::npos);
    b.raise("x");
    EXPECT_TRUE(b.notifications.list_json().find("<n1:x>") == std::string::npos);
    EXPECT_TRUE(b.notifications.list_json().find("<n2:x>") != std::string::npos);
}

TEST(notification_without_memory_for_its_json_is_neither_shown_nor_kept)
{
    Bench b;
    b.desktop.json_fails = true;
    EXPECT_TRUE(b.raise_fails("Memory is low"));
    b.desktop.json_fails = false;
    EXPECT_EQ(b.notifications.list_json(), "[]");
    EXPECT_TRUE(s_shown.empty() && b.desktop.published.empty());
    b.raise("Memory is low");                                    /* the caller tries again */
    EXPECT_EQ(b.notifications.list_json(), "[<n2:Memory is low>]");
    EXPECT_EQ(s_shown.size(), 1u);
}

TEST(notification_that_could_not_be_published_does_not_look_like_a_failed_one)
{
    Bench b;
    b.desktop.publish_fails = true;
    EXPECT_FALSE(b.raise_fails("Memory is low"));
    EXPECT_EQ(b.notifications.list_json(), "[<n1:Memory is low>]");
    EXPECT_EQ(s_shown.size(), 1u);
}

TEST(notification_that_could_not_be_shown_is_not_kept)
{
    Bench b;
    s_show_fails = true;
    EXPECT_TRUE(b.raise_fails("Memory is low"));
    s_show_fails = false;
    EXPECT_EQ(b.notifications.list_json(), "[]");
    EXPECT_TRUE(b.desktop.published.empty());
}

TEST(notification_shown_with_the_last_memory_is_kept_and_does_not_look_like_a_failed_one)
{
    Bench b;
    EXPECT_FALSE(b.raise_fails("Memory is low", "an id too long to fit into the string itself", show_with_the_last_memory));
    s_none.reset();
    EXPECT_EQ(b.notifications.list_json(), "[<an id too long to fit into the string itself:Memory is low>]");
    EXPECT_EQ(s_shown.size(), 1u);
}

TEST(notification_with_no_memory_at_all_leaves_nothing_behind)
{
    Bench b;
    {
        const NoMemory none;
        EXPECT_TRUE(b.raise_fails("A title too long to fit into the string itself"));
    }
    EXPECT_EQ(b.notifications.list_json(), "[]");
    EXPECT_TRUE(s_shown.empty());
}

TEST(notifications_can_be_listed_while_another_task_raises_them)
{
    Bench b;
    std::atomic<bool> done{false};
    std::thread raises([&] {
        for (int i = 0; i < 2000; i++) b.raise("A title too long to fit into the string itself");
        done = true;
    });
    size_t broken = 0;
    while (!done) {
        const std::string list = b.notifications.list_json();
        if (list.front() != '[' || list.back() != ']') broken++;
    }
    raises.join();
    EXPECT_EQ(broken, 0u);
    EXPECT_TRUE(b.notifications.list_json().find("[<n2000:") == 0);
}

#endif /* LIFECYCLE_HOST_TEST */
