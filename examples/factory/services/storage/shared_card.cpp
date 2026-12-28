#include "shared_card.h"

CardState SharedCard::look()
{
    CardState state;
    state.is_mounted = slot_.is_mounted();
    if (!slot_.can_see_card()) {
        state.slot = state.is_mounted ? SlotState::HasCard : SlotState::Unknown;
    } else if (slot_.has_card()) {
        state.slot = SlotState::HasCard;
    } else {
        if (state.is_mounted) take_off();
        state.is_mounted = false;
    }
    if (state.is_mounted || state.slot == SlotState::Empty) why_not_mounted_ = WhyNot::NotTried;
    state.has_failed = why_not_mounted_ == WhyNot::Failed;
    if (state.is_mounted) {
        state.kind = slot_.kind();
        state.bytes = slot_.bytes();
    }
    return state;
}

std::optional<uint32_t> SharedCard::bus_speed_hz()
{
    if (slot_.speed_test_file().is_there() || !look().is_mounted) return std::nullopt;
    return slot_.bus_speed_hz();
}

std::optional<CardSpace> SharedCard::space()
{
    return look().is_mounted ? slot_.space() : std::nullopt;
}

void SharedCard::take_off()
{
    slot_.speed_test_file().remove();
    slot_.unmount();
}

/* A card that failed stays one that failed: there was nothing to unmount. */
void SharedCard::unmount()
{
    take_off();
    if (why_not_mounted_ != WhyNot::Failed) why_not_mounted_ = WhyNot::ByPerson;
}

CardState SharedCard::keep_mounted()
{
    const CardState state = look();
    if (state.slot != SlotState::HasCard || state.is_mounted || why_not_mounted_ != WhyNot::NotTried) return state;
    mount_card(*this);
    return look();
}

void SharedCard::mount_at(uint32_t hz)
{
    if (slot_.is_mounted()) return;
    why_not_mounted_ = WhyNot::NotTried;            /* somebody wants it again */
    slot_.mount_at(hz);
}

void SharedCard::gave_up_mounting()
{
    why_not_mounted_ = WhyNot::Failed;
}
