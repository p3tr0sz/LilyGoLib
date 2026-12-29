#include "card_work.h"

namespace sd_card {

static TestStatus status_of(SpeedTestState state)
{
    switch (state) {
    case SpeedTestState::Done:          return TestStatus::Done;
    case SpeedTestState::NoFile:        return TestStatus::NoFile;
    case SpeedTestState::CardFull:      return TestStatus::CardFull;
    case SpeedTestState::WriteFailed:   return TestStatus::WriteFailed;
    case SpeedTestState::ReadFailed:    return TestStatus::ReadFailed;
    default:                            return TestStatus::Running;
    }
}

CardWork::CardWork(CardStorage &storage, Clock clock, const AppMemory &memory)
    : storage_(storage), clock_(clock), block_(TEST_BLOCK, memory)
{
    look();
}

/* What was measured is of one card: also when another one was mounted between two looks. */
void CardWork::look()
{
    const CardState now = storage_.look();
    if (!now.is_mounted || !(now == card_)) {
        forget_card();
        wants_details_ = now.is_mounted;
    }
    was_stopped_ = was_stopped_ && now.has_failed;          /* what fails from now on is news */
    card_ = now;
    if (!is_mounting() && !is_testing()) until_the_result_.reset();
}

void CardWork::forget_card()
{
    test_.reset();
    details_ = {};
    last_test_ = {};
    has_measured_ = false;
}

void CardWork::read_details_again()
{
    wants_details_ = card_.is_mounted;
}

void CardWork::start_mount()
{
    if (is_mounting() || is_testing()) return;
    was_stopped_ = false;
    mount_.emplace(storage_);
    until_the_result_.emplace();
    if (mount_->state() != MountState::Trying) step_mount();
}

void CardWork::start_test()
{
    if (is_mounting() || is_testing() || !card_.is_mounted) return;
    test_.emplace(storage_, clock_, block_.data());
    until_the_result_.emplace();
}

void CardWork::stop()
{
    was_stopped_ = is_mounting();
    mount_.reset();
    if (test_) end_test(TestStatus::Stopped);
    look();
}

void CardWork::step()
{
    if (mount_) step_mount();
    else if (test_) step_test();
    else if (storage_.may_be_gone()) look();                /* soon again, and not only after a second */
    else if (wants_details_) read_details();
}

void CardWork::step_mount()
{
    if (mount_->step() == MountState::Trying) return;
    mount_.reset();
    look();
}

void CardWork::step_test()
{
    const TestStatus status = status_of(test_->step());
    if (status == TestStatus::Running) return;
    end_test(status);
    look();
}

void CardWork::end_test(TestStatus how)
{
    last_test_ = { how, test_->written_per_second(), test_->read_per_second() };
    if (last_test_.written_per_second || last_test_.read_per_second) has_measured_ = true;
    test_.reset();
    wants_details_ = true;
}

void CardWork::read_details()
{
    wants_details_ = false;
    details_.bus_speed_hz = storage_.bus_speed_hz();
    const std::optional<CardSpace> space = storage_.space_if_known();
    details_.free_bytes = space ? std::optional<uint64_t>(space->free) : std::nullopt;
}

TestResult CardWork::test() const
{
    if (!test_) return last_test_;
    return { TestStatus::Running, test_->written_per_second(), test_->read_per_second() };
}

Progress CardWork::progress() const
{
    if (test_) return { test_->percent(), 0 };
    if (!mount_) return { 0, 0 };
    const size_t speeds = mount_->speed_count();
    return { speeds > 0 ? static_cast<int>(mount_->speeds_tried() * 100 / speeds) : 0, mount_->next_speed_hz() };
}

}   // namespace sd_card
