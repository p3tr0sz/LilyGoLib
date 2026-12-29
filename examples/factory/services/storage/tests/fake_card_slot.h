/**
 * @file  fake_card_slot.h
 * @brief A slot whose card does what the test says, and the file of a speed test on it. Time passes only inside them.
 */
#pragma once

#include "services/storage/card_slot.h"

#include <algorithm>
#include <functional>
#include <mutex>
#include <vector>

inline uint32_t &fake_card_ms()
{
    static uint32_t now_ms = 0;
    return now_ms;
}

inline uint32_t fake_card_clock()
{
    return fake_card_ms();
}

class FakeTestFile final : public SpeedTestFile {
public:
    FileStep create(uint8_t *, size_t, uint32_t test) override
    {
        fake_card_ms() += create_ms;
        creates++;
        test_of_file = test;
        is_there_now = when_created == FileStep::Ok;
        return when_created;
    }

    bool open_to_write() override { return open(); }
    bool open_to_read(uint32_t from) override
    {
        read_from.push_back(from);
        return open();
    }

    FileStep write(const uint8_t *, size_t) override
    {
        fake_card_ms() += write_ms;
        if (!is_open) return FileStep::Failed;
        return ++writes == bad_write ? how_bad : FileStep::Ok;
    }

    bool read(uint8_t *, size_t) override
    {
        fake_card_ms() += read_ms;
        return is_open && ++reads != bad_read;
    }

    bool close() override
    {
        fake_card_ms() += close_ms;
        is_open = false;
        return ++closes != bad_close;
    }

    void remove() override
    {
        if (is_there_now) removes++;
        is_there_now = false;
    }
    void forget() override
    {
        if (is_there_now) forgotten++;
        is_there_now = false;
    }
    bool is_there() const override { return is_there_now; }

    uint32_t create_ms = 0, open_ms = 0, write_ms = 0, read_ms = 0, close_ms = 0;
    FileStep when_created = FileStep::Ok, how_bad = FileStep::Failed;
    uint32_t bad_open = 0, bad_write = 0, bad_read = 0, bad_close = 0;      /* which one goes wrong, from 1; 0: none */

    bool is_there_now = false, is_open = false;
    uint32_t creates = 0, opens = 0, writes = 0, reads = 0, closes = 0, removes = 0, forgotten = 0;
    uint32_t test_of_file = 0;
    std::vector<uint32_t> read_from;

private:
    bool open()
    {
        fake_card_ms() += open_ms;
        is_open = is_there_now && !is_open && ++opens != bad_open;
        return is_open;
    }
};

typedef std::vector<uint32_t> Speeds;

class FakeSlot final : public CardSlot {
public:
    explicit FakeSlot(SpeedTestFile *real_file = nullptr) : file_in_use_(real_file ? *real_file : file) {}

    bool can_see_card() const override { return can_see; }
    bool has_card() override
    {
        reads_of_pin++;
        if (!can_see) asked_blindly = true;
        if (fault_ms_ > fake_card_ms() - fault_since_ms_) {
            fake_card_ms() += FAILED_READ_MS;
            return false;
        }
        if (failed_reads > 0 && failed_reads--) return false;
        return is_in;
    }

    /* From now on; until then each read of the pin says that there is no card, and takes its time. */
    static constexpr uint32_t FAILED_READ_MS = 100;
    void break_bus_for(uint32_t ms)
    {
        fault_since_ms_ = fake_card_ms();
        fault_ms_ = ms;
    }

    bool is_mounted() override { return mounted_hz > 0; }
    std::optional<bool> is_mounted_now() override
    {
        const std::unique_lock<std::mutex> lock(bus, std::try_to_lock);
        if (!lock || is_bus_busy) return std::nullopt;
        return mounted_hz > 0;
    }
    CardKind kind() override { return what_kind; }
    uint64_t bytes() override { return how_large; }
    std::optional<CardSpace> space() override
    {
        counts++;
        return CardSpace{ how_large, how_large / 4 };
    }
    std::optional<CardSpace> space_if_known() override
    {
        if (is_bus_busy) return std::nullopt;
        sectors_read++;
        if (!has_free_count) return std::nullopt;
        return CardSpace{ how_large, how_large / 4 };
    }
    std::optional<uint32_t> bus_speed_hz() override
    {
        if (is_bus_busy) return std::nullopt;
        sectors_read++;
        return std::min<uint32_t>(mounted_hz, 20000000);
    }
    SpeedTestFile &speed_test_file() override { return file_in_use_; }

    uint32_t usual_speed_hz() const override { return usual_hz; }
    bool mount_at(uint32_t hz) override
    {
        if (is_bus_busy) return false;
        tries.push_back(hz);
        if (goes_in_a_try) is_in = goes_in_a_try = false;
        mounted_hz = is_in && hz <= works_up_to_hz ? hz : 0;
        return true;
    }
    bool unmount() override
    {
        if (before_an_unmount) before_an_unmount();
        const std::unique_lock<std::mutex> lock(bus, std::try_to_lock);
        if (!lock || is_bus_busy || busy_unmounts > 0) {
            if (busy_unmounts > 0) busy_unmounts--;
            refused_unmounts++;
            return false;
        }
        unmounts++;
        file_was_there = file_was_there || file.is_there();
        mounted_hz = 0;
        return true;
    }

    std::mutex bus;                                 /* for a test in which another task has it */
    bool is_bus_busy = false;                       /* for one without a task. Whoever needs the bus gives up, as on the watch */
    std::function<void()> before_an_unmount;
    bool can_see = true, is_in = true;
    int failed_reads = 0;                           /* of the pin, from now on: it says that there is none */
    bool goes_in_a_try = false;                     /* taken out while the next speed is tried */
    uint32_t works_up_to_hz = UINT32_MAX, usual_hz = 4000000;
    bool has_free_count = true;
    CardKind what_kind = CardKind::Sdhc;
    uint64_t how_large = 32000000000;
    uint32_t mounted_hz = 0;
    FakeTestFile file;

    Speeds tries;
    int busy_unmounts = 0;                          /* from now on: another task takes the bus right before them */
    int unmounts = 0, refused_unmounts = 0, sectors_read = 0, counts = 0, reads_of_pin = 0;
    bool file_was_there = false;                    /* at an unmount: too late to remove it */
    bool asked_blindly = false;

private:
    SpeedTestFile &file_in_use_;
    uint32_t fault_since_ms_ = 0, fault_ms_ = 0;
};
