#include "firmware_update.h"

namespace {

constexpr uint8_t FIRST_BYTE_OF_AN_IMAGE = 0xE9;

constexpr char NO_FIRMWARE[] = "the file is not a firmware image";
constexpr char TOO_LARGE[] = "the image does not fit the spare slot";
constexpr char NOT_OPENED[] = "the spare slot could not be opened";
constexpr char NOT_WRITTEN[] = "the flash could not be written";
constexpr char CUT_SHORT[] = "the upload was cut short";
constexpr char WATCH_BUSY[] = "the watch was busy; upload the image again";
constexpr char NOT_VERIFIED[] = "the image did not verify";
constexpr char NOT_CHOSEN[] = "the other firmware could not be chosen; the watch keeps the one it runs";
constexpr char NOT_CERTAIN[] = "it is not certain which firmware starts next; do not restart the watch, try again";

}   // namespace

FirmwareUpdateStatus FirmwareUpdate::status() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return { slots_.name(FirmwareSlot::Running), slots_.name(FirmwareSlot::Spare), state_, error_, done_, total_,
             can_roll_back() };
}

UpdateStart FirmwareUpdate::begin(size_t size, uint8_t first_byte)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (state_ == UpdateState::Writing || state_ == UpdateState::Restarting) return UpdateStart::Busy;
    error_ = first_byte != FIRST_BYTE_OF_AN_IMAGE ? NO_FIRMWARE : size > slots_.spare_size() ? TOO_LARGE : nullptr;
    if (error_) return error_ == TOO_LARGE ? UpdateStart::TooLarge : UpdateStart::NoFirmware;
    done_ = 0;
    total_ = size;
    /* The spare slot may be the chosen one already: then the watch runs the other only because it found no firmware
     * there, and would start this upload although nobody commits it. */
    if (!keeps_running_slot()) return fail(NOT_CERTAIN), UpdateStart::Refused;
    if (!slots_.open()) return fail(NOT_OPENED), UpdateStart::Refused;
    slots_.remember_upload();               /* before the first byte is written */
    state_ = UpdateState::Writing;
    return UpdateStart::Started;
}

bool FirmwareUpdate::write(const uint8_t *data, size_t length)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (state_ != UpdateState::Writing) return false;
    const bool fits = length <= total_ - done_;
    if (!fits || !slots_.write(data, length)) {
        slots_.abort();
        return fail(fits ? NOT_WRITTEN : TOO_LARGE);
    }
    done_ += length;
    return true;
}

bool FirmwareUpdate::finish()
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (state_ != UpdateState::Writing) return false;
    if (done_ != total_) {
        slots_.abort();
        return fail(CUT_SHORT);
    }
    if (!slots_.close()) return fail(NOT_VERIFIED);
    if (!keeps_running_slot()) return fail(NOT_CERTAIN);
    state_ = UpdateState::Ready;
    return true;
}

void FirmwareUpdate::cut_off(UploadCut why)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (state_ != UpdateState::Writing) return;
    slots_.abort();
    fail(why == UploadCut::WatchBusy ? WATCH_BUSY : CUT_SHORT);
}

SlotChange FirmwareUpdate::commit()
{
    std::lock_guard<std::mutex> lock(mutex_);
    return state_ == UpdateState::Ready ? choose_spare() : SlotChange::NothingThere;
}

SlotChange FirmwareUpdate::roll_back()
{
    std::lock_guard<std::mutex> lock(mutex_);
    return can_roll_back() ? choose_spare() : SlotChange::NothingThere;
}

void FirmwareUpdate::restart()
{
    std::lock_guard<std::mutex> lock(mutex_);
    slots_.restart();
    state_ = UpdateState::Idle;
    done_ = total_ = 0;
}

bool FirmwareUpdate::can_roll_back() const
{
    if (state_ == UpdateState::Writing || state_ == UpdateState::Restarting) return false;
    return !slots_.has_upload() && slots_.spare_has_worked();
}

/* Writes nothing in the usual case: the slot it runs is the chosen one. */
bool FirmwareUpdate::keeps_running_slot()
{
    if (slots_.starts_next(FirmwareSlot::Running)) return true;
    return slots_.choose_next_start(FirmwareSlot::Running) && slots_.starts_next(FirmwareSlot::Running);
}

/* A refusal leaves the state as it was, so the person can try again. */
SlotChange FirmwareUpdate::choose_spare()
{
    if (slots_.choose_next_start(FirmwareSlot::Spare) && slots_.starts_next(FirmwareSlot::Spare)) {
        slots_.forget_upload();
        error_ = nullptr;
        state_ = UpdateState::Restarting;
        return SlotChange::Done;
    }
    error_ = keeps_running_slot() ? NOT_CHOSEN : NOT_CERTAIN;
    return SlotChange::Refused;
}

bool FirmwareUpdate::fail(const char *error)
{
    state_ = UpdateState::Failed;
    error_ = error;
    return false;
}
