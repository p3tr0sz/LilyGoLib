/**
 * @file  scanner_fixture.h
 * @brief An open scanner on a fake radio, whose time the test moves.
 */
#pragma once

#include "fake_bluetooth.h"

#include <memory>

namespace ble_scan {

struct OpenScanner {
    explicit OpenScanner(const ScanOptions &options = ScanOptions(), ScanStart first = ScanStart::Started,
                         bool is_built_in = true)
    {
        fake_now() = 1000;
        store.options = options;
        bluetooth.result = first;
        bluetooth.is_built_in = is_built_in;
        scanner = std::make_unique<Scanner>(parts());
        scanner->open();
    }

    ScannerParts parts() { return { bluetooth, store, [] { return fake_now(); }, memory.get(), Letters::Latin }; }

    /* A tick every 500 ms, as on the screen. */
    void run(uint32_t ms)
    {
        for (uint32_t done = 0; done < ms; done += Scanner::TICK_MS) {
            fake_now() += Scanner::TICK_MS;
            scanner->tick();
        }
    }

    /* Four seconds, then the end. */
    void finish_scan()
    {
        run(3500);
        fake_now() += 500;
        bluetooth.end();
        scanner->tick();
    }

    std::string status() const { return scanner->status().text; }
    std::string line() const { return scanner->scan_line(); }
    size_t starts() const
    {
        size_t count = 0;
        for (size_t at = 0; (at = bluetooth.log.find("start", at)) != std::string::npos; at++) count++;
        return count;
    }

    template <typename Change> void change(Change change)
    {
        ScanOptions options = scanner->options();
        change(options);
        scanner->change_options(options);
    }

    FakeMemory memory;
    FakeBluetooth bluetooth;
    FakeStore store;
    std::unique_ptr<Scanner> scanner;
};

inline ScanOptions all_devices()
{
    ScanOptions options;
    options.is_named_only = false;
    return options;
}

inline ScanOptions without_auto_refresh()
{
    ScanOptions options;
    options.is_auto_refresh = false;
    return options;
}

}   // namespace ble_scan
