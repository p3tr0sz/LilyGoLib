#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  rotation_test.cpp
 * @brief Host tests for the angles of a rotation, above all with the watch upright.
 */
#include "tools/host_test.h"

#include "services/motion/rotation.h"

#include <cmath>

namespace {

constexpr float HALF = 0.70710678f;             /* sine and cosine of 45 degrees: turned by 90 */

bool is_about(const RotationAngles &angles, float roll, float pitch, float heading)
{
    const auto near = [](float one, float other) { return std::fabs(one - other) < 0.05f; };
    if (near(angles.roll, roll) && near(angles.pitch, pitch) && near(angles.heading, heading)) return true;
    printf("       %.3f %.3f %.3f\n", double(angles.roll), double(angles.pitch), double(angles.heading));
    return false;
}

/* As the chip sends it: whole steps of 1/16384. */
Rotation in_steps(int x, int y, int z, int w)
{
    return { x / 16384.0f, y / 16384.0f, z / 16384.0f, w / 16384.0f };
}

}   // namespace

TEST(rotation_around_one_axis_changes_one_angle)
{
    EXPECT_TRUE(is_about(angles_of({ 0, 0, 0, 1 }), 0, 0, 0));
    EXPECT_TRUE(is_about(angles_of({ HALF, 0, 0, HALF }), 90, 0, 0));
    EXPECT_TRUE(is_about(angles_of({ -HALF, 0, 0, HALF }), -90, 0, 0));
    EXPECT_TRUE(is_about(angles_of({ 0, 0.5f, 0, 0.8660254f }), 0, 60, 0));
    EXPECT_TRUE(is_about(angles_of({ 0, 0, HALF, HALF }), 0, 0, 90));
    EXPECT_EQ(std::fabs(angles_of({ 1, 0, 0, 0 }).roll), 180.0f);
}

TEST(rotation_straight_up_and_down_has_a_pitch_of_90_degrees)
{
    EXPECT_TRUE(std::fabs(angles_of({ 0, HALF, 0, HALF }).pitch - 90) < 0.05f);
    EXPECT_TRUE(std::fabs(angles_of({ 0, -HALF, 0, HALF }).pitch + 90) < 0.05f);
}

TEST(rotation_rounded_to_a_little_over_1_still_has_a_pitch_of_90_degrees)
{
    const Rotation up = in_steps(0, 11586, 0, 11586), down = in_steps(0, -11586, 0, 11586);
    EXPECT_TRUE(2 * up.w * up.y > 1);           /* what asin() has no answer to */
    EXPECT_EQ(angles_of(up).pitch, 90.0f);
    EXPECT_EQ(angles_of(down).pitch, -90.0f);
    EXPECT_TRUE(std::isfinite(angles_of(up).roll) && std::isfinite(angles_of(up).heading));
}

TEST(rotation_has_finite_angles_whatever_the_chip_sends)
{
    int not_finite = 0;
    const int VALUES[] = { -32768, -16384, -11586, -1, 0, 1, 11586, 16384, 32767 };
    for (int x : VALUES) for (int y : VALUES) for (int z : VALUES) for (int w : VALUES) {
        const RotationAngles angles = angles_of(in_steps(x, y, z, w));
        if (!std::isfinite(angles.roll) || !std::isfinite(angles.pitch) || !std::isfinite(angles.heading)) not_finite++;
    }
    EXPECT_EQ(not_finite, 0);
}
#endif
