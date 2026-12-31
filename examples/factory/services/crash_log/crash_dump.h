/**
 * @file  crash_dump.h
 * @brief The core dump that the system has left in a partition of its own.
 */
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

struct CrashSummary {
    std::string build;          /* the first letters of the SHA-256 of the firmware.elf that crashed */
    std::string task;
    uint32_t cause;             /* of the processor: 28 and 29 are a read and a write where nothing is */
    uint32_t wrong_address;     /* what was read or written then */
    std::vector<uint32_t> code_addresses;       /* where the task was, and who had called that */
};

class CrashDump {
public:
    virtual ~CrashDump() = default;
    virtual size_t size() const = 0;            /* 0: there is none, or it is damaged */
    virtual bool read(size_t offset, uint8_t *to, size_t length) const = 0;
    virtual std::optional<CrashSummary> summary() const = 0;
    virtual void forget() = 0;                  /* size() is 0 then */
};
