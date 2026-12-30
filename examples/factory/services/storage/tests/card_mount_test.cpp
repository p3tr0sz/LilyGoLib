#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  card_mount_test.cpp
 * @brief Host tests for mounting in steps: one speed each, and what may happen between two of them.
 */
#include "tools/host_test.h"

#include "fake_card_slot.h"
#include "services/storage/shared_card.h"

#include <optional>
#include <type_traits>
#include <utility>

namespace {

struct Watch {
    FakeSlot slot;
    SharedCard card{ slot, fake_card_clock };
};

template <typename T, typename = void>
struct CanBeNewed : std::false_type {};
template <typename T>
struct CanBeNewed<T, std::void_t<decltype(new T(std::declval<CardStorage &>()))>> : std::true_type {};

/* One that is forgotten would keep the web server from mounting for good. */
static_assert(!CanBeNewed<CardMount>::value, "it is a member or a local variable");
static_assert(!std::is_copy_constructible_v<CardMount> && !std::is_move_constructible_v<CardMount>, "each ends once");

}   // namespace

TEST(card_mount_tries_one_speed_in_a_step_and_stops_at_the_first_that_works)
{
    Watch watch;
    watch.slot.works_up_to_hz = 1000000;
    CardMount mount(watch.card);
    EXPECT_TRUE(watch.slot.tries.empty());
    EXPECT_EQ(mount.speed_count(), 4u);
    for (size_t tried = 1; tried < mount.speed_count(); tried++) {
        const uint32_t next_hz = mount.next_speed_hz();
        EXPECT_TRUE(mount.step() == MountState::Trying);
        EXPECT_EQ(watch.slot.tries.size(), tried);
        EXPECT_EQ(watch.slot.tries.back(), next_hz);
        EXPECT_EQ(mount.speeds_tried(), tried);
    }
    EXPECT_TRUE(mount.step() == MountState::Mounted);
    EXPECT_EQ(watch.slot.mounted_hz, 1000000u);
    EXPECT_EQ(mount.next_speed_hz(), 0u);
}

TEST(card_mount_fails_after_the_last_speed_and_then_does_nothing)
{
    Watch watch;
    watch.slot.works_up_to_hz = 0;
    CardMount mount(watch.card);
    while (mount.step() == MountState::Trying) EXPECT_FALSE(watch.card.look().has_failed);
    EXPECT_TRUE(mount.state() == MountState::Failed);
    EXPECT_TRUE(watch.card.look().has_failed);
    EXPECT_EQ(watch.slot.tries.size(), 4u);
    EXPECT_TRUE(mount.step() == MountState::Failed);
    EXPECT_EQ(watch.slot.tries.size(), 4u);
    EXPECT_FALSE(mount_card(watch.card));
}

TEST(card_mount_that_is_destroyed_before_its_end_tries_no_further_and_has_not_failed)
{
    for (size_t steps = 0; steps < 4; steps++) {
        Watch watch;
        watch.slot.works_up_to_hz = 0;
        {
            CardMount mount(watch.card);
            for (size_t i = 0; i < steps; i++) mount.step();
        }
        EXPECT_EQ(watch.slot.tries.size(), steps);
        EXPECT_FALSE(watch.card.look().has_failed);
    }
}

TEST(card_mount_does_nothing_for_an_empty_slot_or_a_mounted_card)
{
    Watch empty;
    empty.slot.is_in = false;
    CardMount none(empty.card);
    EXPECT_TRUE(none.state() == MountState::NoCard);
    EXPECT_TRUE(none.step() == MountState::NoCard);
    EXPECT_TRUE(empty.slot.tries.empty());
    EXPECT_FALSE(empty.card.look().has_failed);

    Watch mounted;
    mounted.slot.mounted_hz = 4000000;
    CardMount again(mounted.card);
    EXPECT_TRUE(again.state() == MountState::Mounted);
    EXPECT_TRUE(again.step() == MountState::Mounted);
    EXPECT_TRUE(mounted.slot.tries.empty());
}

TEST(card_mount_ends_when_the_card_is_taken_out_between_two_steps)
{
    Watch watch;
    watch.slot.works_up_to_hz = 0;
    CardMount mount(watch.card);
    mount.step();
    watch.slot.is_in = false;
    EXPECT_TRUE(mount.step() == MountState::NoCard);
    EXPECT_EQ(watch.slot.tries.size(), 1u);
    EXPECT_FALSE(watch.card.look().has_failed);
}

/* Before anybody has looked at the slot while it was empty. */
TEST(card_mount_that_ends_without_a_card_has_not_failed_for_the_next_one)
{
    for (const bool goes_during_a_try : { false, true }) {
        Watch watch;
        watch.slot.works_up_to_hz = 0;
        watch.slot.goes_in_a_try = goes_during_a_try;
        CardMount mount(watch.card);
        if (!goes_during_a_try) watch.slot.is_in = false;
        EXPECT_TRUE(mount.step() == MountState::NoCard);
        watch.slot.is_in = true;
        watch.slot.works_up_to_hz = UINT32_MAX;
        EXPECT_TRUE(watch.card.keep_mounted().is_mounted);
    }
}

TEST(card_mount_ends_when_somebody_else_mounted_the_card_between_two_steps)
{
    Watch watch;
    watch.slot.works_up_to_hz = 0;
    CardMount mount(watch.card);
    mount.step();
    watch.slot.mounted_hz = 4000000;
    EXPECT_TRUE(mount.step() == MountState::Mounted);
    EXPECT_EQ(watch.slot.tries.size(), 1u);
}

TEST(card_mount_is_not_disturbed_by_the_web_server_between_two_steps)
{
    Watch watch;
    watch.slot.works_up_to_hz = 0;
    CardMount mount(watch.card);
    watch.card.keep_mounted();
    while (mount.step() == MountState::Trying) {
        EXPECT_FALSE(watch.card.keep_mounted().is_mounted);
        EXPECT_EQ(watch.slot.tries.size(), mount.speeds_tried());
    }
    watch.card.keep_mounted();
    EXPECT_EQ(watch.slot.tries.size(), 4u);
}

/* The web server asks once a second, and would never try a card again that failed. */
TEST(card_mount_that_never_had_the_bus_says_nothing_about_the_card)
{
    Watch watch;
    watch.slot.is_bus_busy = true;
    CardMount mount(watch.card);
    EXPECT_TRUE(mount.step() == MountState::Failed);
    EXPECT_EQ(mount.speeds_tried(), 1u);            /* each one waits for the bus, and holds the thread */
    EXPECT_FALSE(watch.card.look().has_failed);
    EXPECT_FALSE(watch.card.keep_mounted().is_mounted);
    watch.slot.is_bus_busy = false;
    EXPECT_TRUE(watch.card.keep_mounted().is_mounted);
}

TEST(card_mount_that_is_left_changes_nothing_about_what_the_web_server_may_do)
{
    const auto leave_after_two_steps = [](Watch &watch) {
        watch.slot.works_up_to_hz = 0;
        {
            CardMount mount(watch.card);
            mount.step();
            mount.step();
        }
        watch.slot.works_up_to_hz = UINT32_MAX;
        return watch.card.keep_mounted().is_mounted;
    };
    Watch new_card;
    EXPECT_TRUE(leave_after_two_steps(new_card));

    Watch by_person;
    mount_card(by_person.card);
    by_person.card.unmount();
    EXPECT_FALSE(leave_after_two_steps(by_person));

    Watch failed;
    failed.slot.works_up_to_hz = 0;
    mount_card(failed.card);
    EXPECT_FALSE(leave_after_two_steps(failed));
    EXPECT_TRUE(failed.card.look().has_failed);
}

TEST(card_mount_that_has_ended_holds_nobody_up_while_it_is_kept)
{
    Watch watch;
    std::optional<CardMount> mount;
    mount.emplace(watch.card);
    EXPECT_TRUE(mount->step() == MountState::Mounted);
    watch.slot.mounted_hz = 0;                      /* lost in a light sleep */
    EXPECT_TRUE(watch.card.keep_mounted().is_mounted);

    watch.slot.is_in = false;
    mount.emplace(watch.card);                      /* over at once */
    watch.slot.is_in = true;
    watch.card.look();
    watch.slot.mounted_hz = 0;
    EXPECT_TRUE(watch.card.keep_mounted().is_mounted);
    mount.reset();
}

TEST(card_mount_beside_another_one_ends_only_itself)
{
    Watch watch;
    watch.slot.works_up_to_hz = 0;
    CardMount page(watch.card);
    page.step();
    {
        CardMount other(watch.card);
        other.step();
    }
    const size_t tries = watch.slot.tries.size();
    watch.card.keep_mounted();
    EXPECT_EQ(watch.slot.tries.size(), tries);
}

TEST(card_mount_with_little_effort_tries_the_lowest_speed_once_where_the_slot_cannot_be_seen)
{
    Watch blind;
    blind.slot.can_see = false;
    blind.slot.works_up_to_hz = 0;
    EXPECT_FALSE(mount_card(blind.card, MountEffort::OnceIfUnseen));
    EXPECT_EQ(blind.slot.tries, Speeds{ 1000000 });

    Watch seen;
    seen.slot.works_up_to_hz = 0;
    EXPECT_FALSE(mount_card(seen.card, MountEffort::OnceIfUnseen));
    EXPECT_EQ(seen.slot.tries.size(), 4u);

    Watch wanted;
    wanted.slot.can_see = false;
    wanted.slot.works_up_to_hz = 0;
    EXPECT_FALSE(mount_card(wanted.card, MountEffort::EverySpeed));
    EXPECT_EQ(wanted.slot.tries.size(), 4u);
}

TEST(card_mount_on_a_board_without_a_slot_ends_at_once)
{
    Watch watch;
    watch.slot.usual_hz = 0;
    watch.slot.is_in = false;
    EXPECT_FALSE(mount_card(watch.card));
    EXPECT_FALSE(mount_card(watch.card, MountEffort::OnceIfUnseen));
    watch.slot.can_see = false;
    EXPECT_FALSE(mount_card(watch.card));
    EXPECT_FALSE(mount_card(watch.card, MountEffort::OnceIfUnseen));
    EXPECT_TRUE(watch.slot.tries.empty());
}
#endif
