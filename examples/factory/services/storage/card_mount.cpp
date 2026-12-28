#include "mount_speeds.h"
#include "storage.h"

CardMount::CardMount(CardStorage &card, MountEffort effort) : card_(card)
{
    const CardState now = card_.look();
    const bool only_the_lowest = effort == MountEffort::OnceIfUnseen && now.slot == SlotState::Unknown;
    const uint32_t usual_hz = card_.usual_speed_hz();
    const MountSpeeds speeds = only_the_lowest ? lowest_mount_speed(usual_hz) : mount_speeds(usual_hz);
    speeds_ = speeds.hz;
    count_ = speeds.count;
    state_ = state_with(now);
    if (state_ == MountState::Trying) card_.begin_mount();
}

CardMount::~CardMount()
{
    if (state_ == MountState::Trying) card_.end_mount(false);
}

MountState CardMount::state_with(const CardState &card) const
{
    if (card.is_mounted) return MountState::Mounted;
    if (card.slot == SlotState::Empty) return MountState::NoCard;
    return tried_ < count_ ? MountState::Trying : MountState::Failed;
}

uint32_t CardMount::next_speed_hz() const
{
    return state_ == MountState::Trying ? speeds_[tried_] : 0;
}

/* Between two steps the card may have been taken out, or somebody else may have mounted it. */
MountState CardMount::step()
{
    if (state_ != MountState::Trying) return state_;
    state_ = state_with(card_.look());
    if (state_ == MountState::Trying) {
        card_.mount_at(speeds_[tried_++]);
        state_ = state_with(card_.look());
    }
    if (state_ != MountState::Trying) card_.end_mount(state_ == MountState::Failed);
    return state_;
}

bool mount_card(CardStorage &card, MountEffort effort)
{
    CardMount mount(card, effort);
    while (mount.step() == MountState::Trying) {
    }
    return mount.state() == MountState::Mounted;
}
