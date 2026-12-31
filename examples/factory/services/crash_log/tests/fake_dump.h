/**
 * @file  fake_dump.h
 * @brief A core dump of any size for the tests.
 */
#pragma once

#include "services/crash_log/crash_dump.h"

#include <algorithm>

class FakeDump final : public CrashDump {
public:
    explicit FakeDump(const std::string &bytes) : bytes_(bytes) {}

    size_t size() const override { return bytes_.size(); }
    bool read(size_t offset, uint8_t *to, size_t length) const override
    {
        if (is_unreadable) return false;
        std::copy_n(bytes_.begin() + offset, length, to);
        return true;
    }
    std::optional<CrashSummary> summary() const override { return CrashSummary{ "48db4a09b", "loopTask", 28, 0x10, { 0x4226e4f6, 0x42001234 } }; }
    void forget() override { bytes_.clear(); }

    bool is_unreadable = false;

private:
    std::string bytes_;
};
