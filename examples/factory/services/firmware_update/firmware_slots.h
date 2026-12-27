/**
 * @file  firmware_slots.h
 * @brief The two places for firmware in the flash, as a firmware update needs them: esp/ and sim/ implement it.
 *
 * Which one the watch starts from is written down apart from both. Only choose_next_start() changes that.
 */
#pragma once

#include <cstddef>
#include <cstdint>

enum class FirmwareSlot : uint8_t { Running, Spare };

/* One task at a time. */
class FirmwareSlots {
public:
    /* "app0" or "app1" */
    virtual const char *name(FirmwareSlot slot) const = 0;
    virtual size_t spare_size() const = 0;
    /* The spare slot was started from once, and that went well. It says nothing about what was written there since. */
    virtual bool spare_has_worked() const = 0;

    /* Read back from the flash. */
    virtual bool starts_next(FirmwareSlot slot) const = 0;
    /* false: it was refused or could not be written. What starts next then has to be read back. */
    virtual bool choose_next_start(FirmwareSlot slot) = 0;

    /* An upload into the spare slot, from its first byte to its last. After a true, end it with close() or abort().
     * open() itself writes nothing. */
    virtual bool open() = 0;
    virtual bool write(const uint8_t *data, size_t length) = 0;
    /* Checks the whole image. false: it is not one the watch could start. */
    virtual bool close() = 0;
    virtual void abort() = 0;

    /* That the spare slot holds an upload, or a part of one, in place of what worked there. Outlives a restart. */
    virtual void remember_upload() = 0;
    virtual void forget_upload() = 0;
    virtual bool has_upload() const = 0;

    /* Only the simulator returns. */
    virtual void restart() = 0;

protected:
    ~FirmwareSlots() = default;
};
