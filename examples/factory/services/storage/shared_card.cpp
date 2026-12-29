#include "shared_card.h"

/* The slot was just seen empty, in a read that began at read_began_ms. One that has no mounted card is believed at once:
 * nothing is lost by it. */
bool SharedCard::is_mounted_card_gone(uint32_t read_began_ms)
{
    const uint32_t since_ms = since_first_doubt_.elapsed(read_began_ms);
    const bool is_in_doubt = may_be_gone_ && since_ms <= DOUBT_LASTS_MS;
    if (!is_in_doubt) since_first_doubt_.start(clock_());
    may_be_gone_ = !is_in_doubt || since_ms < SURE_AFTER_MS;
    return !may_be_gone_;
}

CardState SharedCard::look()
{
    return look_at_slot(slot_.is_mounted());
}

void SharedCard::poll()
{
    if (!may_be_gone_ || since_first_doubt_.elapsed(clock_()) < SURE_AFTER_MS) return;
    const std::optional<bool> is_mounted = slot_.is_mounted_now();
    if (is_mounted) look_at_slot(*is_mounted);
}

CardState SharedCard::look_at_slot(bool is_mounted)
{
    CardState state;
    state.is_mounted = is_mounted;
    const uint32_t read_began_ms = clock_();
    const bool looks_empty = slot_.can_see_card() && !slot_.has_card();
    if (!looks_empty || !state.is_mounted) may_be_gone_ = false;
    if (!slot_.can_see_card()) {
        state.slot = state.is_mounted ? SlotState::HasCard : SlotState::Unknown;
    } else if (!looks_empty || (state.is_mounted && !is_mounted_card_gone(read_began_ms))) {
        state.slot = SlotState::HasCard;
    } else if (state.is_mounted && !slot_.unmount()) {
        state.slot = SlotState::HasCard;
        may_be_gone_ = true;                    /* somebody else has the bus: poll() tries again */
    } else {
        slot_.speed_test_file().forget();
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
bool SharedCard::unmount()
{
    slot_.speed_test_file().remove();
    if (!slot_.unmount()) return false;
    if (why_not_mounted_ != WhyNot::Failed) why_not_mounted_ = WhyNot::ByPerson;
    return true;
}

CardState SharedCard::keep_mounted()
{
    const CardState state = look();
    if (state.slot != SlotState::HasCard || state.is_mounted) return state;
    if (mounts_under_way_ > 0 || why_not_mounted_ != WhyNot::NotTried) return state;
    mount_card(*this);
    return look();
}

bool SharedCard::mount_at(uint32_t hz)
{
    return slot_.is_mounted() || slot_.mount_at(hz);
}

/* One that was left, or had success, says nothing about the card here: look() sees a mounted one. */
void SharedCard::end_mount(bool has_failed)
{
    mounts_under_way_--;
    if (has_failed) why_not_mounted_ = WhyNot::Failed;
}
