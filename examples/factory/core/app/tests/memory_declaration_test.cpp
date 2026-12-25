#if defined(LIFECYCLE_HOST_TEST)
#include "core/app/memory_declaration.h"

#include "app_fixture.h"
#include "core/app/app_buffers.h"
#include "tools/host_test.h"

#include <initializer_list>
#include <vector>

namespace {

const MemoryKind INTERNAL = MemoryKind::Internal;
const MemoryKind LARGE = MemoryKind::Large;
const size_t KB = 1024;

AppDescription app_with_buffers(const std::vector<AppBuffer> &buffers)
{
    AppDescription app = fixture_app("sample");
    app.buffers = buffers.data();
    app.buffer_count = buffers.size();
    return app;
}

const char *mistake_with(const std::vector<AppBuffer> &buffers)
{
    const char *mistake = memory_declaration_mistake(app_with_buffers(buffers));
    return mistake ? mistake : "none";
}

const char *mistake_with_need(size_t min_free, size_t min_largest)
{
    AppDescription app = fixture_app("sample");
    app.min_free_internal = min_free;
    app.min_largest_internal = min_largest;
    const char *mistake = memory_declaration_mistake(app);
    return mistake ? mistake : "none";
}

}   // namespace

TEST(memory_declaration_of_an_app_that_declares_nothing_is_right)
{
    EXPECT_TRUE(memory_declaration_mistake(fixture_app("sample")) == nullptr);
}

TEST(memory_declaration_with_buffers_of_both_kinds_is_right)
{
    EXPECT_STREQ(mistake_with({ { "a", 1, INTERNAL }, { "b", 150 * KB, LARGE } }), "none");
}

TEST(memory_declaration_buffer_without_a_name)
{
    EXPECT_STREQ(mistake_with({ { "a", 1, INTERNAL }, { nullptr, 1, LARGE } }), "a buffer has no name");
    EXPECT_STREQ(mistake_with({ { "", 1, LARGE } }), "a buffer has no name");
}

TEST(memory_declaration_longest_name_and_one_letter_more)
{
    const std::string longest(LONGEST_BUFFER_NAME, 'n');
    EXPECT_STREQ(mistake_with({ { longest.c_str(), 1, LARGE } }), "none");
    EXPECT_STREQ(mistake_with({ { (longest + "n").c_str(), 1, LARGE } }), "a buffer's name is too long");
}

TEST(memory_declaration_buffer_without_a_size)
{
    EXPECT_STREQ(mistake_with({ { "a", 0, INTERNAL } }), "a buffer has no size");
}

TEST(memory_declaration_list_without_count_and_count_without_list)
{
    AppDescription app = app_with_buffers({});
    const AppBuffer one = { "a", 1, LARGE };
    app.buffers = &one;
    app.buffer_count = 0;
    EXPECT_STREQ(memory_declaration_mistake(app), "its buffers and their count differ");
    app.buffers = nullptr;
    app.buffer_count = 1;
    EXPECT_STREQ(memory_declaration_mistake(app), "its buffers and their count differ");
}

TEST(memory_declaration_most_buffers_and_one_more)
{
    std::vector<AppBuffer> many(AppBuffers::MOST, { "a", 1, INTERNAL });
    EXPECT_STREQ(mistake_with(many), "none");
    many.push_back(many[0]);
    EXPECT_STREQ(mistake_with(many), "it has too many buffers");
}

TEST(memory_declaration_buffers_larger_than_the_chip_together)
{
    EXPECT_STREQ(mistake_with({ { "a", 512 * KB, INTERNAL }, { "b", 8192 * KB, LARGE } }), "none");
    EXPECT_STREQ(mistake_with({ { "a", 512 * KB, INTERNAL }, { "b", 1, INTERNAL } }), "its buffers never fit");
    EXPECT_STREQ(mistake_with({ { "a", 8192 * KB, LARGE }, { "b", 1, LARGE } }), "its buffers never fit");
}

/* 0 - 1 as a size, and two whose sum is 0 again. */
TEST(memory_declaration_sizes_that_overflowed)
{
    EXPECT_STREQ(mistake_with({ { "a", SIZE_MAX, LARGE } }), "its buffers never fit");
    const AppBuffer half = { "half", SIZE_MAX / 2 + 1, LARGE };
    EXPECT_STREQ(mistake_with({ half, half }), "its buffers never fit");
}

TEST(memory_declaration_old_app_may_state_a_need_but_no_buffers)
{
    const std::vector<AppBuffer> one = { { "a", 1, LARGE } };
    AppDescription app = app_with_buffers(one);
    app.frame = AppFrame::OldApp;
    EXPECT_STREQ(memory_declaration_mistake(app), "an old app cannot have buffers");
    app.buffers = nullptr;
    app.buffer_count = 0;
    app.min_free_internal = 40 * KB;
    EXPECT_TRUE(memory_declaration_mistake(app) == nullptr);
}

TEST(memory_declaration_need_that_makes_sense)
{
    EXPECT_STREQ(mistake_with_need(40 * KB, 20 * KB), "none");
    EXPECT_STREQ(mistake_with_need(40 * KB, 40 * KB), "none");
    EXPECT_STREQ(mistake_with_need(40 * KB, 0), "none");
    EXPECT_STREQ(mistake_with_need(0, 20 * KB), "none");
    EXPECT_STREQ(mistake_with_need(20 * KB, 40 * KB), "it needs more in one piece than in all");
}

TEST(memory_declaration_need_that_can_never_be_met)
{
    EXPECT_STREQ(mistake_with_need(512 * KB, 512 * KB), "none");
    EXPECT_STREQ(mistake_with_need(512 * KB + 1, 0), "it needs more than there ever is");
    EXPECT_STREQ(mistake_with_need(0, SIZE_MAX), "it needs more than there ever is");
}
#endif
