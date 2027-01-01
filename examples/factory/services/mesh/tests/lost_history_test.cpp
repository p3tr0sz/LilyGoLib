#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lost_history_test.cpp
 * @brief A person is told once that the history was lost, whoever noticed it.
 */
#include "services/mesh/lost_history.h"

#include "tools/host_test.h"

using namespace mesh;

TEST(mesh_lost_history_is_told_once)
{
    KeptValues kept;
    EXPECT_FALSE(LostHistory(kept).is_untold());
    LostHistory(kept).happened();
    EXPECT_TRUE(LostHistory(kept).is_untold());
    LostHistory history(kept);
    history.was_told();
    EXPECT_FALSE(history.is_untold());
    EXPECT_FALSE(LostHistory(kept).is_untold());
    history.happened();
    EXPECT_TRUE(history.is_untold() && LostHistory(kept).is_untold());
}
#endif
