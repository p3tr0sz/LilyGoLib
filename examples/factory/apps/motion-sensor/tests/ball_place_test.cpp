#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  ball_place_test.cpp
 * @brief Host tests for where the ball lies.
 */
#include "apps/motion-sensor/domain/ball_place.h"
#include "tools/host_test.h"

using namespace motion_sensor;

namespace {

constexpr int32_t FREE = 56;

bool lies_at(float roll, float pitch, int32_t x, int32_t y)
{
    const BallPlace place = ball_place(roll, pitch, FREE);
    if (place.x == x && place.y == y) return true;
    printf("       at %d, %d\n", int(place.x), int(place.y));
    return false;
}

}   // namespace

TEST(ball_lies_in_the_middle_when_the_watch_is_level)
{
    EXPECT_TRUE(lies_at(0, 0, 0, 0));
    EXPECT_TRUE(lies_at(-0.4f, 0.9f, 0, 0));
}

TEST(ball_rolls_right_by_pitch_and_down_by_twice_the_roll)
{
    EXPECT_TRUE(lies_at(0, 20, 20, 0));
    EXPECT_TRUE(lies_at(0, -20, -20, 0));
    EXPECT_TRUE(lies_at(10, 0, 0, 20));
    EXPECT_TRUE(lies_at(-10, 30.7f, 30, -20));
}

TEST(ball_reaches_the_edge_and_stops_there)
{
    EXPECT_TRUE(lies_at(0, 56, 56, 0));
    EXPECT_TRUE(lies_at(0, 57, 56, 0) || lies_at(0, 57, 55, 0));
    EXPECT_TRUE(lies_at(28, 0, 0, 56));
    EXPECT_TRUE(lies_at(-28, 0, 0, -56));
}

TEST(ball_stays_on_the_round_dial_in_every_position_of_the_watch)
{
    int outside = 0;
    for (int roll = -180; roll <= 180; roll++) {
        for (int pitch = -90; pitch <= 90; pitch++) {
            const BallPlace place = ball_place(roll, pitch, FREE);
            if (place.x * place.x + place.y * place.y > FREE * FREE) outside++;
        }
    }
    EXPECT_EQ(outside, 0);
}

TEST(ball_at_the_edge_keeps_its_direction)
{
    const BallPlace place = ball_place(45, 90, FREE);       /* as far down as right */
    EXPECT_EQ(place.x, place.y);
    EXPECT_TRUE(place.x >= 38 && place.x <= 40);
}

TEST(ball_does_not_move_on_a_dial_without_room)
{
    const BallPlace place = ball_place(90, 90, 0);
    EXPECT_EQ(place.x, 0);
    EXPECT_EQ(place.y, 0);
}
#endif
