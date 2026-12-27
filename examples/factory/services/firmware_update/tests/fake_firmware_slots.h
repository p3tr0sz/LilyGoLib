/**
 * @file  fake_firmware_slots.h
 * @brief Two slots and the note which one starts next, for the tests. It behaves as the flash does: an upload leaves the
 *        note alone, and only an image that is whole can be chosen.
 */
#pragma once

#include "services/firmware_update/firmware_slots.h"

#include <functional>
#include <string>

class FakeFirmwareSlots final : public FirmwareSlots {
public:
    /* What a test chooses */
    bool opens = true, writes = true, verifies = true;
    std::function<bool(FirmwareSlot)> may_choose = [](FirmwareSlot) { return true; };
    /* The note is written although the function reports an error, or the other way round. */
    bool writes_note_when_refused = false, forgets_to_write_note = false;
    bool worked[2] = { true, true };

    /* What it sees */
    int running = 0, next = 0;
    std::string log;

    const char *name(FirmwareSlot slot) const override { return at(slot) == 0 ? "app0" : "app1"; }
    size_t spare_size() const override { return 1000; }
    bool spare_has_worked() const override { return worked[at(FirmwareSlot::Spare)]; }
    bool starts_next(FirmwareSlot slot) const override { return next == at(slot); }

    bool choose_next_start(FirmwareSlot slot) override
    {
        log += slot == FirmwareSlot::Running ? "choose-running " : "choose-spare ";
        const bool is_allowed = may_choose(slot);
        if (is_allowed ? !forgets_to_write_note : writes_note_when_refused) next = at(slot);
        return is_allowed;
    }

    bool open() override { return log += "open ", opens; }
    bool write(const uint8_t *, size_t) override { return writes; }
    bool close() override { return log += "close ", verifies; }
    void abort() override { log += "abort "; }

    void remember_upload() override { upload_in_ = at(FirmwareSlot::Spare); }
    void forget_upload() override { upload_in_ = -1; }
    bool has_upload() const override { return upload_in_ == at(FirmwareSlot::Spare); }

    void restart() override
    {
        log += "restart ";
        running = next;
    }

private:
    int at(FirmwareSlot slot) const { return slot == FirmwareSlot::Running ? running : 1 - running; }

    int upload_in_ = -1;
};
