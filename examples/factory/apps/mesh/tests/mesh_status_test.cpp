#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  mesh_status_test.cpp
 * @brief The line about the radio.
 */
#include "apps/mesh/application/mesh_status.h"

#include "tools/host_test.h"

#include <initializer_list>

using namespace mesh;

TEST(mesh_status_says_where_the_watch_listens)
{
    StatusText text;
    write_status(RadioState::Listening, long_fast_in_europe(), "LongFast", text);
    EXPECT_STREQ(text, "Listening on LongFast, 869.525 MHz");
    write_status(RadioState::Silent, long_fast_in_europe(), "LongFast", text);
    EXPECT_STREQ(text, "Silent on LongFast, 869.525 MHz");
}

TEST(mesh_status_is_never_cut_off)
{
    for (const RadioState state : { RadioState::Refused, RadioState::Listening, RadioState::Silent, RadioState::WaitingToSend, RadioState::OnAir,
                                    RadioState::HasUsedItsTime, RadioState::Broken }) {
        StatusText text;
        write_status(state, long_fast_in_europe(), "LongFast", text);
        EXPECT_TRUE(strlen(text) > 0 && strlen(text) < sizeof(text) - 1);
        EXPECT_EQ(is_problem(state), state == RadioState::Refused || state == RadioState::Broken);
    }
}
#endif
