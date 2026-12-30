#if defined(LIFECYCLE_HOST_TEST)
#include "core/app/arranged_ids.h"

#include "tools/host_test.h"

TEST(joined_ids_are_there_once_and_the_first_ones_lead)
{
    EXPECT_TRUE(joined_without_doubles({ "b", "a", "b" }, { "a", "c", "c" }) == (Ids{ "b", "a", "c" }));
    EXPECT_TRUE(joined_without_doubles({}, {}).empty());
}

TEST(absent_ids_follow_the_one_they_were_behind)
{
    EXPECT_TRUE(arranged_with_absent({ "d", "b" }, { "a", "b", "c", "d" }) == (Ids{ "a", "d", "b", "c" }));
}

TEST(arranged_id_that_was_not_there_before_brings_no_other_along)
{
    EXPECT_TRUE(arranged_with_absent({ "new", "a" }, { "a", "b" }) == (Ids{ "new", "a", "b" }));
}
#endif
