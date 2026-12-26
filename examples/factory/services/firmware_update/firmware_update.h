/**
 * @file  firmware_update.h
 * @brief An update of the firmware from the web desktop: upload, then commit, or never. Until the commit the watch goes on
 *        starting the firmware it runs, whatever happens to the upload.
 *
 *   if (update.begin(size, first_byte) != UpdateStart::Started) refuse();
 *   while (more) if (!update.write(data, length)) break;          // or cut_off()
 *   if (update.finish()) ...
 *   if (update.commit() == SlotChange::Done) { answer(); update.restart(); }
 *
 * After a commit or a roll-back that did not work the watch must not be restarted by it: error() has the reason, which
 * also says when it is not certain what starts next.
 */
#pragma once

#include "firmware_slots.h"

#include <mutex>

enum class UpdateState : uint8_t {
    Idle,
    Writing,
    Ready,          /* uploaded and checked, not chosen */
    Failed,
    Restarting,     /* another slot is chosen, and the restart follows */
};

enum class UpdateStart : uint8_t {
    Started,
    Busy,           /* another upload is written, or the watch restarts */
    TooLarge,
    NoFirmware,     /* its first byte is not that of an image: nothing was touched */
    Refused,        /* by the flash */
};

enum class UploadCut : uint8_t { ConnectionLost, WatchBusy };

enum class SlotChange : uint8_t { Done, NothingThere, Refused };

struct FirmwareUpdateStatus {
    const char *running_slot, *spare_slot;
    UpdateState state;
    const char *error;                      /* a constant, or nullptr */
    size_t done, total;
    bool can_roll_back;
};

/* Any task. */
class FirmwareUpdate {
public:
    explicit FirmwareUpdate(FirmwareSlots &slots) : slots_(slots) {}

    FirmwareUpdateStatus status() const;

    UpdateStart begin(size_t size, uint8_t first_byte);
    /* false: the upload has failed, and is closed. */
    bool write(const uint8_t *data, size_t length);
    /* Fewer bytes than announced are a failure too. */
    bool finish();
    /* The rest does not come, or cannot be written. Nothing happens if no upload is being written. */
    void cut_off(UploadCut why);

    SlotChange commit();
    SlotChange roll_back();
    void restart();

private:
    bool can_roll_back() const;
    bool keeps_running_slot();
    SlotChange choose_spare();
    bool fail(const char *error);

    mutable std::mutex mutex_;              /* guards everything below, and the slots */
    FirmwareSlots &slots_;
    UpdateState state_ = UpdateState::Idle;
    const char *error_ = nullptr;
    size_t done_ = 0, total_ = 0;
};

/* The watch's flash, or the simulator's. */
FirmwareUpdate &firmware_update();
