/**
 * @file  bluetooth_scan.h
 * @brief The watch's one Bluetooth scanner, shared by the open app and what runs in the background, among it the scan of
 *        the desktop (desktop_scan.h).
 *
 * One scan runs at a time. The open app wins: its scan ends a background scan early, and a background scan cannot
 * start while the app scans. Whoever scans holds Bluetooth itself (services/bluetooth/) from before start() until
 * after stop().
 *
 * Locks, or the watch hangs:
 *  1. A listener is called on the Bluetooth task, or on the task that takes the scanner over. It may take a mutex of
 *     its own for a moment, to copy the report. It never calls start() or stop(), and never waits for another task.
 *  2. stop() and start() wait for a report that is being delivered. So nobody calls them while holding a mutex that
 *     a listener takes.
 *  3. The scanner calls listeners and NimBLE without a lock of its own.
 */
#pragma once

#include "advertisement.h"
#include "desktop_scan.h"

#include <array>
#include <chrono>

enum class ScanMode : uint8_t { Passive, Active };          /* Active also asks each device for more */
enum class ScanFor : uint8_t { Background, OpenApp };

struct BluetoothScanSettings {
    ScanFor who = ScanFor::Background;
    ScanMode mode = ScanMode::Active;
    uint16_t listening_ms = 100;        /* of every 100 ms */
    uint16_t answer_ms = 0;             /* Active: reported without an answer after this time; 0: when the scan ends */
    uint8_t most_devices = 64;          /* of one scan; later ones are not reported */
    uint32_t duration_ms = 5000;
};

enum class ScanStart : uint8_t {
    Started,
    NotInThisBuild,
    BluetoothOff,
    Busy,           /* another scan runs, and it is not a background scan that the open app may end */
    Failed,
};

enum class ScanEnd : uint8_t {
    Finished,       /* the time was up */
    TakenOver,      /* the open app scans now */
    Interrupted,    /* early, with Bluetooth still on: NimBLE needed the chip, or the chip was reset */
    BluetoothOff,   /* early: Bluetooth was switched off */
};

/* A device is reported once in a scan, as both kinds, however often it advertises: the chip remembers the last 100
 * devices and passes each on only once. With more of them around it forgets some, and those are reported again. */
struct BluetoothReport {
    enum class Kind : uint8_t {
        First,      /* heard; an answer may follow */
        Complete,   /* the same again, with the answer if one came */
    };

    Kind kind = Kind::Complete;
    std::array<uint8_t, 6> address = {};    /* in the order people write it */
    uint8_t address_type = 0;               /* public, random, and both resolved: 0 to 3 */
    int8_t rssi = 0;
    bool is_connectable = false;
    bool is_scannable = false;
    bool is_legacy = true;                  /* false: Bluetooth 5 extended advertising */
    uint16_t advertised_bytes = 0;          /* of `data`; the rest is the answer */
    const uint8_t *data = nullptr;          /* only valid during the call; see Advertisement */
    size_t length = 0;
};

class BluetoothScanListener {
public:
    virtual void heard(const BluetoothReport &report) noexcept = 0;
    /* Nothing more comes of this scan. Not called when stop() ended it. */
    virtual void ended(ScanEnd how) noexcept = 0;

protected:
    ~BluetoothScanListener() = default;
};

class BluetoothScanner {
public:
    /* Any task but the Bluetooth task, and for one listener always the same. Reports may come before this returns.
     * A listener whose own scan runs gets a new one, and hears nothing more of the old one. Takes a few ms. When the
     * Bluetooth chip or its task is stuck, and another scan is just starting, about 13 s at worst: that start and ours
     * take 5 s each, ending the other scan 3 s. About 16 s for a listener that first stops its own scan (3 s), when
     * another one starts in between. The UI watchdog restarts the watch after 20 s (HW_UI_WATCHDOG_MS). Read from
     * NimBLE's code, not measured. */
    virtual ScanStart start(const BluetoothScanSettings &settings, BluetoothScanListener &listener) = 0;

    /* The listener is not called any more once this returns, so it may be destroyed. Does nothing for one that is not
     * scanning. Takes a few ms. For the open app at most 5 s, when the Bluetooth chip does not answer: NimBLE gives a
     * command 2 s, one of another task may be before ours, and the radio waits 1 s for NimBLE's task. */
    virtual void stop(BluetoothScanListener &listener) = 0;

    /* false: still busy after this time. A true is no promise, another task may be faster. */
    virtual bool wait_until_free(std::chrono::milliseconds limit) = 0;

    virtual bool is_in_this_build() const = 0;

protected:
    ~BluetoothScanner() = default;
};

BluetoothScanner &bluetooth_scanner();
