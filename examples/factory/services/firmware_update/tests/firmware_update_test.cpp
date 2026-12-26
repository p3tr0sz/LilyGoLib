#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  firmware_update_test.cpp
 * @brief Host tests for an update of the firmware: which slot starts after a restart, whatever happened before it.
 */
#include "tools/host_test.h"

#include "fake_firmware_slots.h"
#include "services/firmware_update/firmware_update.h"

namespace {

constexpr uint8_t IMAGE = 0xE9;
constexpr size_t SIZE = 100;

struct Watch {
    FakeFirmwareSlots slots;
    FirmwareUpdate update{ slots };

    UpdateStart begin(size_t size = SIZE) { return update.begin(size, IMAGE); }
    bool write(size_t length)
    {
        const uint8_t bytes[2 * SIZE] = { IMAGE };
        return update.write(bytes, length);
    }
    bool upload() { return begin() == UpdateStart::Started && write(SIZE / 2) && write(SIZE / 2) && update.finish(); }
    UpdateState state() const { return update.status().state; }
    bool can_roll_back() const { return update.status().can_roll_back; }
    std::string error() const { return update.status().error ? update.status().error : ""; }

    /* Somebody presses the button: what the update remembers is gone, what is in the flash stays. */
    const char *slot_after_a_restart()
    {
        slots.restart();
        return slots.name(FirmwareSlot::Running);
    }
};

}   // namespace

TEST(firmware_upload_nobody_commits_does_not_start_after_a_restart)
{
    Watch watch;
    EXPECT_TRUE(watch.upload());
    EXPECT_TRUE(watch.state() == UpdateState::Ready);
    EXPECT_EQ(watch.slots.log, "open close ");              /* the note which slot starts was not touched */
    EXPECT_STREQ(watch.slot_after_a_restart(), "app0");
}

TEST(firmware_that_is_committed_starts_after_the_restart)
{
    Watch watch;
    EXPECT_TRUE(watch.upload());
    EXPECT_TRUE(watch.update.commit() == SlotChange::Done);
    EXPECT_TRUE(watch.state() == UpdateState::Restarting);
    EXPECT_EQ(watch.slots.log, "open close choose-spare ");   /* the restart is left to the caller, who answers first */
    watch.update.restart();
    EXPECT_STREQ(watch.update.status().running_slot, "app1");
    EXPECT_TRUE(watch.state() == UpdateState::Idle);
}

TEST(firmware_is_committed_only_once)
{
    Watch watch;
    watch.upload();
    EXPECT_TRUE(watch.update.commit() == SlotChange::Done);
    EXPECT_TRUE(watch.update.commit() == SlotChange::NothingThere);
    EXPECT_STREQ(watch.slot_after_a_restart(), "app1");
}

TEST(firmware_commit_without_a_finished_upload_changes_nothing)
{
    Watch watch;
    EXPECT_TRUE(watch.update.commit() == SlotChange::NothingThere);
    watch.begin();
    EXPECT_TRUE(watch.update.commit() == SlotChange::NothingThere);
    watch.write(SIZE);
    EXPECT_TRUE(watch.update.commit() == SlotChange::NothingThere);
    EXPECT_EQ(watch.slots.log, "open ");
}

TEST(firmware_upload_that_is_too_short_or_cut_off_is_closed_and_cannot_be_committed)
{
    Watch too_short;
    too_short.begin();
    too_short.write(SIZE - 1);
    EXPECT_FALSE(too_short.update.finish());
    Watch cut_off;
    cut_off.begin();
    cut_off.write(SIZE / 2);
    cut_off.update.cut_off(UploadCut::ConnectionLost);
    for (Watch *watch : { &too_short, &cut_off }) {
        EXPECT_TRUE(watch->state() == UpdateState::Failed);
        EXPECT_EQ(watch->error(), "the upload was cut short");
        EXPECT_EQ(watch->slots.log, "open abort ");
        EXPECT_TRUE(watch->update.commit() == SlotChange::NothingThere);
        EXPECT_TRUE(watch->upload());                       /* the next one works */
    }
}

TEST(firmware_upload_a_busy_watch_gives_up_says_so_and_can_be_repeated)
{
    Watch watch;
    watch.begin();
    watch.update.cut_off(UploadCut::WatchBusy);
    EXPECT_TRUE(watch.state() == UpdateState::Failed);
    EXPECT_EQ(watch.error(), "the watch was busy; upload the image again");
    EXPECT_EQ(watch.slots.log, "open abort ");
    EXPECT_TRUE(watch.upload());
}

TEST(firmware_upload_that_ends_with_its_connection_is_cut_off_only_once)
{
    Watch watch;
    watch.update.cut_off(UploadCut::ConnectionLost);
    EXPECT_TRUE(watch.state() == UpdateState::Idle);
    watch.upload();
    watch.update.cut_off(UploadCut::ConnectionLost);
    EXPECT_TRUE(watch.state() == UpdateState::Ready);
}

TEST(firmware_upload_with_more_than_it_announced_fails)
{
    Watch watch;
    watch.begin();
    EXPECT_FALSE(watch.write(SIZE + 1));
    EXPECT_TRUE(watch.state() == UpdateState::Failed);
    EXPECT_FALSE(watch.write(1));
    EXPECT_FALSE(watch.update.finish());
    EXPECT_EQ(watch.slots.log, "open abort ");
}

TEST(firmware_upload_that_does_not_verify_cannot_be_committed)
{
    Watch watch;
    watch.slots.verifies = false;
    EXPECT_FALSE(watch.upload());
    EXPECT_EQ(watch.error(), "the image did not verify");
    EXPECT_TRUE(watch.update.commit() == SlotChange::NothingThere);
    EXPECT_STREQ(watch.slot_after_a_restart(), "app0");
}

TEST(firmware_upload_the_flash_refuses_fails)
{
    Watch watch;
    watch.slots.writes = false;
    EXPECT_FALSE(watch.upload());
    EXPECT_EQ(watch.error(), "the flash could not be written");
    watch.slots.opens = false;
    EXPECT_TRUE(watch.begin() == UpdateStart::Refused);
    EXPECT_TRUE(watch.state() == UpdateState::Failed);
}

TEST(firmware_upload_of_another_kind_of_file_or_one_that_is_too_large_touches_nothing)
{
    Watch watch;
    EXPECT_TRUE(watch.update.begin(SIZE, 'P') == UpdateStart::NoFirmware);
    EXPECT_TRUE(watch.begin(1001) == UpdateStart::TooLarge);
    EXPECT_FALSE(watch.error().empty());
    EXPECT_EQ(watch.slots.log, "");
    EXPECT_TRUE(watch.can_roll_back());
    EXPECT_TRUE(watch.begin(1000) == UpdateStart::Started);
    EXPECT_TRUE(watch.error().empty());
}

TEST(second_firmware_upload_waits_for_nobody_and_does_not_mix_with_the_first)
{
    Watch watch;
    watch.begin();
    EXPECT_TRUE(watch.begin() == UpdateStart::Busy);
    watch.write(SIZE);
    EXPECT_TRUE(watch.update.finish());
    watch.update.commit();
    EXPECT_TRUE(watch.begin() == UpdateStart::Busy);        /* it would destroy what starts in a moment */
}

TEST(firmware_can_be_uploaded_again_after_one_that_was_not_committed)
{
    Watch watch;
    EXPECT_TRUE(watch.upload());
    EXPECT_TRUE(watch.upload());
    EXPECT_STREQ(watch.update.status().spare_slot, "app1");
    EXPECT_TRUE(watch.update.commit() == SlotChange::Done);
    EXPECT_STREQ(watch.slot_after_a_restart(), "app1");
}

TEST(firmware_commit_the_flash_refuses_says_so_and_the_watch_keeps_its_firmware)
{
    Watch watch;
    watch.upload();
    watch.slots.may_choose = [](FirmwareSlot slot) { return slot == FirmwareSlot::Running; };
    EXPECT_TRUE(watch.update.commit() == SlotChange::Refused);
    EXPECT_TRUE(watch.error().find("keeps the one it runs") != std::string::npos);
    EXPECT_TRUE(watch.state() == UpdateState::Ready);       /* the person can try again */
    EXPECT_STREQ(watch.slot_after_a_restart(), "app0");
}

TEST(firmware_commit_that_reports_an_error_but_was_written_is_taken_back)
{
    Watch watch;
    watch.upload();
    watch.slots.may_choose = [](FirmwareSlot slot) { return slot == FirmwareSlot::Running; };
    watch.slots.writes_note_when_refused = true;
    EXPECT_TRUE(watch.update.commit() == SlotChange::Refused);
    EXPECT_STREQ(watch.slot_after_a_restart(), "app0");
}

TEST(firmware_commit_that_reports_success_but_was_not_written_is_refused)
{
    Watch watch;
    watch.upload();
    watch.slots.forgets_to_write_note = true;
    EXPECT_TRUE(watch.update.commit() == SlotChange::Refused);
    EXPECT_STREQ(watch.slot_after_a_restart(), "app0");
}

TEST(firmware_commit_says_when_it_is_not_certain_what_starts_next)
{
    Watch watch;
    watch.upload();
    watch.slots.may_choose = [](FirmwareSlot) { return false; };
    watch.slots.next = 2;                                   /* neither: the note is damaged */
    EXPECT_TRUE(watch.update.commit() == SlotChange::Refused);
    EXPECT_TRUE(watch.error().find("not certain") != std::string::npos);
}

/* The chosen slot held no firmware that starts, so the watch runs the other one. */
TEST(firmware_upload_into_the_slot_that_is_chosen_already_first_chooses_the_running_one)
{
    Watch watch;
    watch.slots.next = 1;
    EXPECT_TRUE(watch.upload());
    EXPECT_EQ(watch.slots.log, "choose-running open close ");
    EXPECT_STREQ(watch.slot_after_a_restart(), "app0");
}

TEST(firmware_upload_is_refused_when_the_running_slot_cannot_be_chosen)
{
    Watch watch;
    watch.slots.next = 1;
    watch.slots.may_choose = [](FirmwareSlot) { return false; };
    EXPECT_TRUE(watch.begin() == UpdateStart::Refused);
    EXPECT_EQ(watch.slots.log, "choose-running ");          /* the spare slot was not touched */
    EXPECT_TRUE(watch.state() == UpdateState::Failed);
}

TEST(firmware_upload_is_not_ready_when_the_running_slot_is_not_chosen_at_its_end)
{
    Watch watch;
    watch.begin();
    watch.write(SIZE);
    watch.slots.next = 1;
    watch.slots.may_choose = [](FirmwareSlot) { return false; };
    EXPECT_FALSE(watch.update.finish());
    EXPECT_TRUE(watch.state() == UpdateState::Failed);
    EXPECT_FALSE(watch.error().empty());
}

TEST(firmware_rolls_back_to_the_one_before)
{
    Watch watch;
    EXPECT_TRUE(watch.can_roll_back());
    EXPECT_TRUE(watch.update.roll_back() == SlotChange::Done);
    EXPECT_FALSE(watch.can_roll_back());
    EXPECT_TRUE(watch.update.roll_back() == SlotChange::NothingThere);
    EXPECT_STREQ(watch.slot_after_a_restart(), "app1");
}

TEST(firmware_does_not_roll_back_to_a_slot_that_never_worked)
{
    Watch watch;
    watch.slots.worked[1] = false;
    EXPECT_FALSE(watch.can_roll_back());
    EXPECT_TRUE(watch.update.roll_back() == SlotChange::NothingThere);
    EXPECT_EQ(watch.slots.log, "");
}

/* What worked there is overwritten, from the first byte on. */
TEST(firmware_does_not_roll_back_to_an_upload_also_after_a_restart)
{
    Watch watch;
    watch.begin();
    EXPECT_FALSE(watch.can_roll_back());
    watch.update.cut_off(UploadCut::ConnectionLost);
    EXPECT_FALSE(watch.can_roll_back());
    watch.upload();
    EXPECT_TRUE(watch.update.roll_back() == SlotChange::NothingThere);
    watch.slot_after_a_restart();
    FirmwareUpdate after_the_restart(watch.slots);
    EXPECT_FALSE(after_the_restart.status().can_roll_back);
    EXPECT_TRUE(after_the_restart.roll_back() == SlotChange::NothingThere);
}

/* Not a byte of the slot was touched, so what worked there still does. */
TEST(firmware_can_still_roll_back_when_the_upload_could_not_even_begin)
{
    Watch watch;
    watch.slots.opens = false;
    EXPECT_TRUE(watch.begin() == UpdateStart::Refused);
    EXPECT_TRUE(watch.can_roll_back());
    EXPECT_TRUE(watch.update.roll_back() == SlotChange::Done);
}

/* A good upload waits for its commit, and somebody picks a wrong file next. */
TEST(firmware_that_is_ready_stays_so_when_a_wrong_file_follows)
{
    Watch watch;
    watch.upload();
    EXPECT_TRUE(watch.update.begin(SIZE, 'P') == UpdateStart::NoFirmware);
    EXPECT_TRUE(watch.state() == UpdateState::Ready);
    EXPECT_TRUE(watch.update.commit() == SlotChange::Done);
    EXPECT_TRUE(watch.error().empty());
}

/* It was committed, crashed at its start, and the bootloader took the other one again. */
TEST(firmware_that_did_not_start_can_be_replaced_and_is_not_rolled_back_to)
{
    Watch watch;
    watch.upload();
    EXPECT_TRUE(watch.update.commit() == SlotChange::Done);
    watch.slots.worked[1] = false;
    watch.slots.next = 0;
    FirmwareUpdate after_the_restart(watch.slots);
    EXPECT_FALSE(after_the_restart.status().can_roll_back);
    EXPECT_TRUE(after_the_restart.begin(SIZE, IMAGE) == UpdateStart::Started);
}

TEST(firmware_rolls_back_again_after_a_commit)
{
    Watch watch;
    watch.upload();
    watch.update.commit();
    watch.update.restart();
    EXPECT_TRUE(watch.can_roll_back());                     /* app0, which ran until now */
    EXPECT_TRUE(watch.update.roll_back() == SlotChange::Done);
    EXPECT_STREQ(watch.slot_after_a_restart(), "app0");
}

TEST(firmware_forgets_the_upload_only_with_the_commit_that_worked)
{
    Watch watch;
    watch.upload();
    EXPECT_TRUE(watch.slots.has_upload());
    watch.slots.may_choose = [](FirmwareSlot slot) { return slot == FirmwareSlot::Running; };
    watch.update.commit();
    EXPECT_TRUE(watch.slots.has_upload());
    watch.slots.may_choose = [](FirmwareSlot) { return true; };
    watch.update.commit();
    EXPECT_FALSE(watch.slots.has_upload());
}

TEST(firmware_roll_back_the_flash_refuses_says_so)
{
    Watch watch;
    watch.slots.may_choose = [](FirmwareSlot slot) { return slot == FirmwareSlot::Running; };
    EXPECT_TRUE(watch.update.roll_back() == SlotChange::Refused);
    EXPECT_FALSE(watch.error().empty());
    EXPECT_TRUE(watch.state() == UpdateState::Idle);
    EXPECT_STREQ(watch.slot_after_a_restart(), "app0");
}

#endif /* LIFECYCLE_HOST_TEST */
