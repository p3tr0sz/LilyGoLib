#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  readable_text_test.cpp
 * @brief Text from the radio that is no text.
 */
#include "apps/mesh/domain/readable_text.h"

#include "tools/host_test.h"

#include <string>
#include <vector>

using namespace mesh;

static std::string readable(std::string_view text, size_t size = 40)
{
    std::vector<char> to(size);
    copy_readable(text, to.data(), size);
    return to.data();
}

TEST(mesh_text_that_is_right_stays_as_it_is)
{
    for (const char *text : { "", "Hello", "Zażółć gęślą jaźń", "€ 😀" }) EXPECT_EQ(readable(text), text);
}

TEST(mesh_text_stays_on_one_line)
{
    EXPECT_EQ(readable("a\nb\tc\r\x7F" "d"), "a b c  d");
    EXPECT_EQ(readable(std::string_view("a\0b", 3)), "a b");
}

TEST(mesh_text_without_sense_becomes_question_marks)
{
    EXPECT_EQ(readable("\xFF\x80z"), "??z");
    EXPECT_EQ(readable("\xC0\xAF"), "??");              /* longer than needed */
    EXPECT_EQ(readable("\xED\xA0\x80"), "???");         /* half of a pair of UTF-16 */
    EXPECT_EQ(readable("\xF4\x90\x80\x80"), "????");    /* past the last letter */
    EXPECT_EQ(readable("a\xE2\x82"), "a??");            /* cut off */
}

TEST(mesh_text_is_never_cut_within_a_letter)
{
    EXPECT_EQ(readable("ab€", 6), "ab€");
    EXPECT_EQ(readable("ab€", 5), "ab");
    EXPECT_EQ(readable("abc", 1), "");
}
#endif
