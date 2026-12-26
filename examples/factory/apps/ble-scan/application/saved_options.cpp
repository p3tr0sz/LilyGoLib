#include "saved_options.h"

#include "app_id.h"
#include "scan_options_text.h"

#include <new>

namespace ble_scan {

std::optional<SavedOptions::Choice> SavedOptions::last() const noexcept
{
    Choice choice;
    if (kept_.read(APP_ID, &choice, sizeof(choice))) return choice;
    try {
        std::string text;
        if (file_.read(text)) choice.options = read_scan_options(text);
    } catch (const std::bad_alloc &) {
        return std::nullopt;
    }
    return choice;
}

std::optional<ScanOptions> SavedOptions::load() const noexcept
{
    const std::optional<Choice> choice = last();
    if (!choice) return std::nullopt;
    return choice->options;
}

bool SavedOptions::write(const ScanOptions &options) const noexcept
{
    try {
        return file_.write(write_scan_options(options));
    } catch (const std::bad_alloc &) {
        return false;
    }
}

/* Without memory to keep it, the choice is in the file; without both, it lasts until the app closes. */
void SavedOptions::save(const ScanOptions &options) const noexcept
{
    const std::optional<Choice> before = last();
    if (before && options == before->options && !before->has_to_be_written) return;
    const Choice now = { options, !write(options) };
    kept_.keep(APP_ID, &now, sizeof(now));
}

}   // namespace ble_scan
