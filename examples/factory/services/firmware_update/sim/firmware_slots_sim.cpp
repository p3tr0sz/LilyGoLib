/**
 * @file  firmware_slots_sim.cpp
 * @brief Two slots of the simulator, which keep no firmware. A restart only changes places. A test makes the choice of a
 *        slot fail once with POST /api/_dev/refuse {"resource": "Firmware slot"}.
 */
#ifndef ARDUINO

#include "../firmware_update.h"

#include "core/lifecycle/refusal_switch.h"

namespace {

constexpr size_t SLOT_SIZE = 4 * 1024 * 1024;
constexpr size_t SMALLEST_IMAGE = 24;       /* its header */

class SimulatedSlots final : public FirmwareSlots {
public:
    const char *name(FirmwareSlot slot) const override { return at(slot) == 0 ? "app0" : "app1"; }
    size_t spare_size() const override { return SLOT_SIZE; }
    bool spare_has_worked() const override { return true; }
    bool starts_next(FirmwareSlot slot) const override { return next_ == at(slot); }

    bool choose_next_start(FirmwareSlot slot) override
    {
        if (refusal_switch_take("Firmware slot")) return false;
        next_ = at(slot);
        return true;
    }

    bool open() override
    {
        written_ = 0;
        return true;
    }
    bool write(const uint8_t *, size_t length) override
    {
        written_ += length;
        return true;
    }
    bool close() override { return written_ >= SMALLEST_IMAGE; }
    void abort() override {}

    void remember_upload() override { upload_in_ = at(FirmwareSlot::Spare); }
    void forget_upload() override { upload_in_ = -1; }
    bool has_upload() const override { return upload_in_ == at(FirmwareSlot::Spare); }
    void restart() override { running_ = next_; }

private:
    int at(FirmwareSlot slot) const { return slot == FirmwareSlot::Running ? running_ : 1 - running_; }

    int running_ = 0, next_ = 0;
    int upload_in_ = -1;
    size_t written_ = 0;
};

}   // namespace

FirmwareUpdate &firmware_update()
{
    static SimulatedSlots slots;
    /* Never destroyed: a request may still ask for it when the simulator quits. */
    static FirmwareUpdate &update = *new FirmwareUpdate(slots);
    return update;
}

#endif /* !ARDUINO */
