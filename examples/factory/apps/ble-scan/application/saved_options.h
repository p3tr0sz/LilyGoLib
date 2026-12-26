/**
 * @file  saved_options.h
 * @brief The options in a file, so that they are there again after a restart. While the watch runs, the last choice
 *        counts, also when the file could not be written.
 */
#pragma once

#include "scan_options_store.h"
#include "services/kept_until_restart/kept_until_restart.h"

#include <string>

namespace ble_scan {

class OptionsFile {
public:
    virtual bool read(std::string &text) const = 0;          /* false: there is none that can be read */
    virtual bool write(const std::string &text) const = 0;   /* false: not in the flash; the copy on the card does not count */

protected:
    ~OptionsFile() = default;
};

/* UI thread. Throws nothing: LVGL calls the app when a switch is tapped. */
class SavedOptions final : public ScanOptionsStore {
public:
    SavedOptions(const OptionsFile &file, KeptValues &kept) : file_(file), kept_(kept) {}

    std::optional<ScanOptions> load() const noexcept override;

    /* Writes only what is new, or what could not be written before. */
    void save(const ScanOptions &options) const noexcept override;

private:
    struct Choice {
        ScanOptions options;
        bool has_to_be_written = false;
    };

    std::optional<Choice> last() const noexcept;       /* none: no memory to read the file */
    bool write(const ScanOptions &options) const noexcept;

    const OptionsFile &file_;
    KeptValues &kept_;
};

}   // namespace ble_scan
