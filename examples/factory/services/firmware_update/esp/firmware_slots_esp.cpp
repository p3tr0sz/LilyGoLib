/**
 * @file  firmware_slots_esp.cpp
 * @brief The app partitions of the watch, with ESP-IDF's own update functions.
 *
 * Not Arduino's Update: its end() also chooses the new slot. Of the functions here only esp_ota_set_boot_partition()
 * writes which slot starts next (the partition "otadata"); esp_ota_begin(), _write(), _end() and _abort() do not.
 */
#ifdef ARDUINO

#include "../firmware_update.h"

#include <Arduino.h>
#include <Preferences.h>
#include <esp_ota_ops.h>
#include <string.h>

namespace {

/* The name of the slot an upload was written to and not committed. In NVS and not in config/: that is copied to the card,
 * and this is true for the flash of this watch only.
 *
 * It only keeps "Roll back" from starting such an upload. A mark that is missing or cannot be read is safe:
 * esp_ota_set_boot_partition() checks the whole image itself, and when it refuses, the person is told and the watch goes
 * on. What it would start then is the upload, if that is a whole one. */
constexpr char NVS_SPACE[] = "fw_update", NVS_UPLOAD_IN[] = "upload_in";

class AppPartitions final : public FirmwareSlots {
public:
    AppPartitions() : running_(esp_ota_get_running_partition()), spare_(esp_ota_get_next_update_partition(nullptr))
    {
        Preferences stored;
        if (stored.begin(NVS_SPACE, true)) stored.getString(NVS_UPLOAD_IN, upload_in_, sizeof(upload_in_));
    }

    const char *name(FirmwareSlot slot) const override
    {
        const esp_partition_t *partition = at(slot);
        return partition ? partition->label : "?";
    }

    size_t spare_size() const override { return spare_ ? spare_->size : 0; }

    bool spare_has_worked() const override
    {
        esp_ota_img_states_t state;
        return spare_ && esp_ota_get_state_partition(spare_, &state) == ESP_OK && state == ESP_OTA_IMG_VALID;
    }

    bool starts_next(FirmwareSlot slot) const override
    {
        const esp_partition_t *next = esp_ota_get_boot_partition();
        return next && at(slot) && next->address == at(slot)->address;
    }

    bool choose_next_start(FirmwareSlot slot) override { return esp_ota_set_boot_partition(at(slot)) == ESP_OK; }

    /* Erases as it writes, so nothing here. To erase the whole slot first would hold up the watch for many seconds. */
    bool open() override { return spare_ && esp_ota_begin(spare_, OTA_WITH_SEQUENTIAL_WRITES, &upload_) == ESP_OK; }

    bool write(const uint8_t *data, size_t length) override { return esp_ota_write(upload_, data, length) == ESP_OK; }

    bool close() override { return esp_ota_end(upload_) == ESP_OK; }

    void abort() override { esp_ota_abort(upload_); }

    void remember_upload() override
    {
        if (has_upload()) return;
        strlcpy(upload_in_, name(FirmwareSlot::Spare), sizeof(upload_in_));
        Preferences stored;
        if (!stored.begin(NVS_SPACE, false) || !stored.putString(NVS_UPLOAD_IN, upload_in_)) {
            log_w("firmware update: not noted, so after a restart roll back would start the upload");
        }
    }

    void forget_upload() override
    {
        if (!upload_in_[0]) return;
        upload_in_[0] = 0;
        Preferences stored;
        if (stored.begin(NVS_SPACE, false)) stored.remove(NVS_UPLOAD_IN);
    }

    /* A mark that could not be removed does no harm: after the commit the watch runs that slot, and the spare one has
     * another name. */
    bool has_upload() const override { return strcmp(upload_in_, name(FirmwareSlot::Spare)) == 0; }

    void restart() override
    {
        delay(1000);                        /* the answer to the desktop is on its way */
        esp_restart();
    }

private:
    const esp_partition_t *at(FirmwareSlot slot) const { return slot == FirmwareSlot::Running ? running_ : spare_; }

    const esp_partition_t *const running_, *const spare_;
    esp_ota_handle_t upload_ = 0;
    char upload_in_[17] = "";               /* a partition's name has at most 16 letters */
};

}   // namespace

FirmwareUpdate &firmware_update()
{
    static AppPartitions slots;
    static FirmwareUpdate update(slots);
    return update;
}

#endif /* ARDUINO */
