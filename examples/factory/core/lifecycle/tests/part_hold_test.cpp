#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  part_hold_test.cpp
 * @brief Host tests for part_hold on its own; with an open app: one_owner_part.
 */
#include "tools/host_test.h"

#include "core/lifecycle/part_hold.h"

namespace {

void keep(void) {}

}  // namespace

TEST(part_hold_takes_its_part_once_and_gives_it_back_once)
{
    OneOwnerPart part("Lamp");
    PartHold desk(part, "the desk", keep);
    resource_error_t error = {};
    EXPECT_TRUE(&desk.part() == &part);
    EXPECT_FALSE(desk.is_held());
    EXPECT_TRUE(desk.take(&error));
    EXPECT_TRUE(desk.take(&error));
    EXPECT_TRUE(desk.is_held());
    EXPECT_EQ(resource_counter_holders(&part.counted), 1);
    desk.give_back();
    desk.give_back();
    EXPECT_FALSE(desk.is_held());
    EXPECT_EQ(resource_counter_holders(&part.counted), 0);
}

TEST(part_hold_that_was_never_taken_gives_nothing_back)
{
    OneOwnerPart part("Lamp");
    PartHold desk(part, "the desk", keep), other(part, "the other desk", keep);
    resource_error_t error = {};
    EXPECT_TRUE(desk.take(&error));
    other.give_back();
    EXPECT_TRUE(desk.is_held());
    EXPECT_EQ(resource_counter_holders(&part.counted), 1);
    desk.give_back();
}

TEST(part_hold_that_is_refused_is_not_held_and_says_who_has_the_part)
{
    OneOwnerPart part("Lamp");
    PartHold desk(part, "the desk", keep), other(part, "the other desk", keep);
    resource_error_t error = {};
    EXPECT_TRUE(desk.take(&error));
    EXPECT_FALSE(other.take(&error));
    EXPECT_FALSE(other.is_held());
    EXPECT_STREQ(error.message, "Lamp is in use by the desk.");
    desk.give_back();
    EXPECT_TRUE(other.take(&error));
    other.give_back();
}

namespace {

PartHold *s_willing = nullptr;
void give_willing_back(void) { s_willing->give_back(); }

}  // namespace

TEST(part_hold_can_wait_for_a_part_without_asking_for_it)
{
    OneOwnerPart part("Lamp");
    PartHold willing(part, "the desk", give_willing_back), waiting(part, "the other desk", keep);
    s_willing = &willing;
    resource_error_t error = {};
    EXPECT_FALSE(waiting.is_held_by_another());
    EXPECT_TRUE(willing.take(&error));
    EXPECT_TRUE(waiting.is_held_by_another());
    EXPECT_FALSE(willing.is_held_by_another());
    EXPECT_FALSE(waiting.take_if_free(&error));
    EXPECT_STREQ(error.message, "Lamp is in use by the desk.");
    EXPECT_TRUE(willing.is_held());
    willing.give_back();
    EXPECT_TRUE(waiting.take_if_free(&error));
    EXPECT_TRUE(waiting.take_if_free(&error));
    EXPECT_EQ(resource_counter_holders(&part.counted), 1);
    waiting.give_back();
}

#endif /* LIFECYCLE_HOST_TEST */
