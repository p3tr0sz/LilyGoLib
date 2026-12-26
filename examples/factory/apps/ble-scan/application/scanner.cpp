#include "scanner.h"

#include "heard_device.h"

#include <algorithm>

namespace ble_scan {

static constexpr uint32_t LATEST_END_MS = SCAN_MS + 3000;       /* then the end was lost, and nobody waits for it */
static constexpr uint32_t SOON_MS = 1000;
static constexpr uint32_t REDRAW_WHILE_SCANNING_MS = 2000;
static constexpr uint32_t REDRAW_MS = 3000;

Scanner::Scanner(const ScannerParts &parts)
    : bluetooth_(parts.bluetooth), store_(parts.store), now_(parts.now), letters_(parts.letters),
      places_(HEARD_DEVICES, parts.memory), devices_(places_.data()), copy_(SHOWN_DEVICES, parts.memory),
      saved_(parts.store.load()), options_(saved_.value_or(ScanOptions()))
{
    shown_.devices = copy_.data();
}

Scanner::~Scanner()
{
    bluetooth_.stop(*this);
}

void Scanner::open()
{
    if (!can_scan()) return show_status(ScanStatus::NotInThisBuild);
    list_drawn_ms_ = now_();
    start();
}

void Scanner::scan_now()
{
    if (!can_scan()) return show_status(ScanStatus::DemoScan);
    start();
}

void Scanner::clear()
{
    if (!can_scan()) return show_status(ScanStatus::DemoCleared);
    {
        std::lock_guard<std::mutex> lock(mutex_);
        devices_.clear();
    }
    shown_ = {};
    selected_.reset();
    has_changed_ = true;
    start();
}

BluetoothScanSettings Scanner::settings() const
{
    BluetoothScanSettings settings;
    settings.who = ScanFor::OpenApp;
    settings.mode = options_.is_active ? ScanMode::Active : ScanMode::Passive;
    settings.listening_ms = options_.is_active ? 100 : 60;
    settings.answer_ms = options_.is_active ? 650 : 0;
    settings.most_devices = DeviceList::MOST;
    settings.duration_ms = SCAN_MS;
    return settings;
}

/* Stops first: then an end that is still here belongs to the scan before, and can be thrown away. */
void Scanner::start()
{
    bluetooth_.stop(*this);
    take_end();
    plan_.cancel();
    const ScanStart result = bluetooth_.start(settings(), *this);
    started_ms_ = now_();
    is_scanning_ = result == ScanStart::Started;
    if (!is_scanning_) return say_not_started(result);
    show_status(ScanStatus::Scanning);
    write_running(options_, scan_line_);
}

void Scanner::say_not_started(ScanStart why)
{
    const uint32_t now = now_();
    scan_again_in(now, interval_ms(options_.every));
    if (why == ScanStart::BluetoothOff) return show_status(ScanStatus::BluetoothOff);
    if (why != ScanStart::Failed) return show_status(ScanStatus::Unavailable);
    show_status(ScanStatus::FailedToStart);
    if (plan_.has_next()) write_retry(plan_, now, scan_line_);
}

void Scanner::scan_again_in(uint32_t from_ms, uint32_t delay_ms)
{
    if (options_.is_auto_refresh) plan_.scan_in(from_ms, delay_ms);
    else plan_.cancel();
}

void Scanner::tick()
{
    if (!can_scan()) return;
    if (plan_.is_due(now_())) start();
    /* The end before the devices: then the devices are all of the scan's, and the status counts every one. */
    const std::optional<End> end = is_scanning_ ? end_of_scan() : std::nullopt;
    fetch_devices();
    if (end) finish(*end);
    if (!is_scanning_) write_waiting(options_, plan_, now_(), scan_line_);
}

/* Also of a scan whose end never came: nobody knows what it missed. */
std::optional<Scanner::End> Scanner::end_of_scan()
{
    const std::optional<End> end = take_end();
    if (end || now_() - started_ms_ <= LATEST_END_MS) return end;
    bluetooth_.stop(*this);
    return End{ ScanEnd::Interrupted, now_() };
}

std::optional<Scanner::End> Scanner::take_end()
{
    std::lock_guard<std::mutex> lock(mutex_);
    const std::optional<End> end = end_;
    end_.reset();
    return end;
}

void Scanner::finish(const End &end)
{
    is_scanning_ = false;
    has_changed_ = true;
    scan_again_in(end.at_ms, interval_ms(options_.every));
    if (end.how == ScanEnd::BluetoothOff) show_status(ScanStatus::BluetoothOff);
    else if (end.how == ScanEnd::Interrupted) show_status(ScanStatus::Interrupted);
    else if (shown_.count) show_status(ScanStatus::Found);
    else show_status(shown_.all_count ? ScanStatus::OnlyUnnamed : ScanStatus::NoDevices);
}

void Scanner::fetch_devices()
{
    size_t count;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        devices_.forget_old(now_());
        count = devices_.count();
        std::copy(devices_.begin(), devices_.end(), copy_.begin());
    }
    shown_ = shown_devices(copy_.data(), count, options_.is_named_only ? Show::NamedOnly : Show::AllDevices);
}

void Scanner::show_status(ScanStatus status)
{
    status_ = status;
    counted_all_ = shown_.all_count;
    counted_named_ = shown_.named_count;
}

bool Scanner::is_list_due() const
{
    if (!can_scan()) return false;
    if (is_list_wanted_ || (has_changed_ && !is_scanning_)) return true;
    return now_() - list_drawn_ms_ > (is_scanning_ ? REDRAW_WHILE_SCANNING_MS : REDRAW_MS);
}

void Scanner::list_drawn()
{
    has_changed_ = false;
    is_list_wanted_ = false;
    list_drawn_ms_ = now_();
}

const char *Scanner::empty_list_text() const
{
    const bool is_named_only = options_.is_named_only;
    if (!can_scan()) return "BLE scan is not available in this build.";
    if (is_named_only && shown_.all_count && !shown_.named_count) return "Only unnamed devices hidden by filter.";
    if (is_scanning_) return is_named_only ? "Scanning for named devices..." : "Scanning...";
    return is_named_only ? "No named BLE devices found." : "No BLE devices found.";
}

const FoundDevice *Scanner::selected() const
{
    return selected_ ? shown_.find(*selected_) : nullptr;
}

const FoundDevice *Scanner::selected_or_first()
{
    if (const FoundDevice *device = selected()) return device;
    selected_.reset();
    if (!shown_.count) return nullptr;
    selected_ = shown_.devices[0].id;
    return shown_.devices;
}

void Scanner::change_options(const ScanOptions &wanted)
{
    if (!can_scan()) return;
    const ScanOptions before = options_;
    options_ = wanted;
    if (saved_) store_.save(options_);
    if (wanted.is_active != before.is_active) mode_changed();
    if (wanted.is_auto_refresh != before.is_auto_refresh) auto_refresh_changed();
    if (wanted.is_named_only != before.is_named_only) filter_changed();
    if (wanted.every != before.every) interval_changed();
}

void Scanner::mode_changed()
{
    if (is_scanning_) return start();
    scan_again_in(now_(), SOON_MS);
    show_status(ScanStatus::SettingsUpdated);
}

void Scanner::auto_refresh_changed()
{
    if (options_.is_auto_refresh) {
        if (!is_scanning_) scan_again_in(now_(), SOON_MS);
        show_status(ScanStatus::AutoRefreshOn);
    } else {
        plan_.cancel();
        show_status(is_scanning_ ? ScanStatus::AutoRefreshOff : ScanStatus::Ready);
    }
}

void Scanner::filter_changed()
{
    selected_.reset();
    is_list_wanted_ = true;
    fetch_devices();
    show_status(options_.is_named_only ? ScanStatus::NamedOnly : ScanStatus::AllDevices);
}

void Scanner::interval_changed()
{
    if (!is_scanning_) scan_again_in(now_(), SOON_MS);
    show_status(ScanStatus::IntervalUpdated);
}

void Scanner::heard(const BluetoothReport &report) noexcept
{
    const FoundDevice device = heard_device(report, now_(), letters_);
    std::lock_guard<std::mutex> lock(mutex_);
    devices_.hear(device);
}

void Scanner::ended(ScanEnd how) noexcept
{
    const uint32_t now = now_();
    std::lock_guard<std::mutex> lock(mutex_);
    end_ = End{ how, now };
}

}   // namespace ble_scan
