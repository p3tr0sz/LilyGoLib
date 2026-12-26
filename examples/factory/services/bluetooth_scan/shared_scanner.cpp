#include "shared_scanner.h"

#include "core/time/steady_wait.h"

ScanStart SharedScanner::start(const BluetoothScanSettings &settings, BluetoothScanListener &listener)
{
    if (!is_in_this_build()) return ScanStart::NotInThisBuild;

    Lock lock(mutex_);
    changed_.wait(lock, [this] { return !is_radio_taken_; });
    if (listener_ && listener_ != &listener && settings.who <= who_) return ScanStart::Busy;
    is_radio_taken_ = true;
    BluetoothScanListener *before = dismiss(lock);
    if (before && before != &listener) told_ = before;
    lock.unlock();
    take_radio_from(before, listener);

    lock.lock();
    const uint32_t scan = ++scan_;
    listener_ = &listener;
    who_ = settings.who;
    lock.unlock();
    const ScanStart result = radio_.start(scan, settings, *this);

    if (result != ScanStart::Started) {
        lock.lock();
        dismiss(lock);
        lock.unlock();
    }
    give_radio_back();
    return result;
}

void SharedScanner::stop(BluetoothScanListener &listener)
{
    Lock lock(mutex_);
    changed_.wait(lock, [&] { return !is_radio_taken_ || listener_ != &listener; });
    if (listener_ != &listener) {
        changed_.wait(lock, [&] { return told_ != &listener; });
        return;
    }
    is_radio_taken_ = true;
    const bool was_running = dismiss(lock) != nullptr;
    lock.unlock();
    if (was_running) radio_.cancel();
    give_radio_back();
}

bool SharedScanner::wait_until_free(std::chrono::milliseconds limit)
{
    Lock lock(mutex_);
    return steady_wait(changed_, lock, limit, [this] { return !is_radio_taken_ && !listener_; });
}

/* Nobody listens after this, and nobody is being told anything. Returns who did; nullptr: the scan had ended. */
BluetoothScanListener *SharedScanner::dismiss(Lock &lock)
{
    changed_.wait(lock, [this] { return !told_; });
    BluetoothScanListener *before = listener_;
    listener_ = nullptr;
    return before;
}

/* told_ is set already, so a stop() of that listener waits until it has heard. */
void SharedScanner::take_radio_from(BluetoothScanListener *before, const BluetoothScanListener &next)
{
    if (!before) return;
    if (before != &next) {
        before->ended(ScanEnd::TakenOver);
        end_telling();
    }
    radio_.cancel();
}

void SharedScanner::give_radio_back()
{
    std::lock_guard<std::mutex> lock(mutex_);
    is_radio_taken_ = false;
    changed_.notify_all();
}

/* false: this scan is over. */
bool SharedScanner::begin_telling(Lock &lock, uint32_t scan)
{
    changed_.wait(lock, [this] { return !told_; });
    if (scan != scan_ || !listener_) return false;
    told_ = listener_;
    return true;
}

void SharedScanner::end_telling()
{
    std::lock_guard<std::mutex> lock(mutex_);
    told_ = nullptr;
    changed_.notify_all();
}

void SharedScanner::radio_heard(uint32_t scan, const BluetoothReport &report)
{
    Lock lock(mutex_);
    if (!begin_telling(lock, scan)) return;
    BluetoothScanListener &listener = *told_;
    lock.unlock();
    listener.heard(report);
    end_telling();
}

void SharedScanner::radio_ended(uint32_t scan, ScanEnd how)
{
    Lock lock(mutex_);
    if (!begin_telling(lock, scan)) return;
    BluetoothScanListener &listener = *told_;
    listener_ = nullptr;
    lock.unlock();
    listener.ended(how);
    end_telling();
}
