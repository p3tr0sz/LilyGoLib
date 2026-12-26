#include "saved_options.h"

#include "app_id.h"
#include "scan_options_text.h"

#include <new>

namespace ble_scan {

SavedOptions::Choice SavedOptions::last() const noexcept
{
    Choice choice;
    if (kept_.read(APP_ID, &choice, sizeof(choice))) return choice;
    try {
        std::string text;
        if (file_.read(text)) choice.options = read_scan_options(text);
    } catch (const std::bad_alloc &) {
        choice.has_to_be_written = true;        /* nobody knows what is in the file */
    }
    return choice;
}

bool SavedOptions::write(const ScanOptions &options) noexcept
{
    try {
        return file_.write(write_scan_options(options));
    } catch (const std::bad_alloc &) {
        return false;
    }
}

/* Without memory to keep it, the choice is in the file; without both, it lasts until the app closes. */
void SavedOptions::save(const ScanOptions &options) noexcept
{
    const Choice before = last();
    if (options == before.options && !before.has_to_be_written) return;
    const Choice now = { options, !write(options) };
    kept_.keep(APP_ID, &now, sizeof(now));
}

}   // namespace ble_scan
