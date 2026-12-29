#include "shared_card.h"

/* The slot was just seen empty. One that has no mounted card is believed at once: nothing is lost by it. */
bool SharedCard::is_mounted_card_gone()
{
    const uint32_t now_ms = clock_();
    if (!may_be_gone_) since_first_doubt_.start(now_ms);
    may_be_gone_ = since_first_doubt_.elapsed(now_ms) < SURE_AFTER_MS;
    return !may_be_gone_;
}

CardState SharedCard::look()
{
    CardState state;
    state.is_mounted = slot_.is_mounted();
    const bool looks_empty = slot_.can_see_card() && !slot_.has_card();
    if (!looks_empty || !state.is_mounted) may_be_gone_ = false;
    if (!slot_.can_see_card()) {
        state.slot = state.is_mounted ? SlotState::HasCard : SlotState::Unknown;
    } else if (!looks_empty || (state.is_mounted && !is_mounted_card_gone())) {
        state.slot = SlotState::HasCard;
    } else {
        slot_.speed_test_file().forget();
        if (state.is_mounted) slot_.unmount();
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

bool SharedCard::can_use_card()
{
    return look().is_mounted && !may_be_gone_;
}

/* During a SpeedTest it would count as time of the test. */
bool SharedCard::can_read_sectors()
{
    return !slot_.speed_test_file().is_there() && can_use_card();
}

std::optional<uint32_t> SharedCard::bus_speed_hz()
{
    return can_read_sectors() ? slot_.bus_speed_hz() : std::nullopt;
}

std::optional<CardSpace> SharedCard::space()
{
    return can_use_card() ? slot_.space() : std::nullopt;
}

std::optional<CardSpace> SharedCard::space_if_known()
{
    return can_read_sectors() ? slot_.space_if_known() : std::nullopt;
}

/* A card that failed stays one that failed: there was nothing to unmount. */
void SharedCard::unmount()
{
    slot_.speed_test_file().remove();
    slot_.unmount();
    if (why_not_mounted_ != WhyNot::Failed) why_not_mounted_ = WhyNot::ByPerson;
}

CardState SharedCard::keep_mounted()
{
    const CardState state = look();
    if (state.slot != SlotState::HasCard || state.is_mounted) return state;
    if (mounts_under_way_ > 0 || why_not_mounted_ != WhyNot::NotTried) return state;
    mount_card(*this);
    return look();
}

void SharedCard::mount_at(uint32_t hz)
{
    if (!slot_.is_mounted()) slot_.mount_at(hz);
}

/* One that was left, or had success, says nothing about the card here: look() sees a mounted one. */
void SharedCard::end_mount(bool has_failed)
{
    mounts_under_way_--;
    if (has_failed) why_not_mounted_ = WhyNot::Failed;
}
