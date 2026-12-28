/**
 * @file  fake_card_slot.h
 * @brief A slot whose card does what the test says, and the file of a speed test on it. Time passes only inside them.
 */
#pragma once

#include "services/storage/card_slot.h"

#include <algorithm>
#include <cstring>
#include <string>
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
    FileStep create(const uint8_t *block, size_t bytes) override
    {
        first_block.assign(reinterpret_cast<const char *>(block), bytes);
        fake_card_ms() += create_ms;
        creates++;
        is_there_now = when_created == FileStep::Ok;
        return when_created;
    }

    FileStep write(const uint8_t *, size_t) override
    {
        fake_card_ms() += write_ms;
        return ++writes == bad_write ? how_bad : FileStep::Ok;
    }

    FileStep end_writing() override
    {
        fake_card_ms() += end_ms;
        return when_ended;
    }

    bool start_reading() override
    {
        fake_card_ms() += open_ms;
        return can_open;
    }

    bool read(uint8_t *, size_t) override
    {
        fake_card_ms() += read_ms;
        return ++reads != bad_read;
    }

    void remove() override
    {
        if (is_there_now) removes++;
        is_there_now = false;
    }
    bool is_there() const override { return is_there_now; }

    uint32_t create_ms = 0, write_ms = 0, end_ms = 0, open_ms = 0, read_ms = 0;
    FileStep when_created = FileStep::Ok, when_ended = FileStep::Ok, how_bad = FileStep::Failed;
    bool can_open = true;
    uint32_t bad_write = 0, bad_read = 0;           /* which one goes wrong, from 1; 0: none */

    bool is_there_now = false;
    uint32_t creates = 0, writes = 0, reads = 0, removes = 0;
    std::string first_block;
};

typedef std::vector<uint32_t> Speeds;

class FakeSlot final : public CardSlot {
public:
    bool can_see_card() const override { return can_see; }
    bool has_card() override
    {
        if (!can_see) asked_blindly = true;
        return is_in;
    }

    bool is_mounted() override { return mounted_hz > 0; }
    CardKind kind() override { return what_kind; }
    uint64_t bytes() override { return how_large; }
    std::optional<CardSpace> space() override { return CardSpace{ how_large, how_large / 4 }; }
    std::optional<uint32_t> bus_speed_hz() override
    {
        sectors_read++;
        return std::min<uint32_t>(mounted_hz, 20000000);
    }
    SpeedTestFile &speed_test_file() override { return file; }

    uint32_t usual_speed_hz() const override { return usual_hz; }
    void mount_at(uint32_t hz) override
    {
        tries.push_back(hz);
        mounted_hz = is_in && hz <= works_up_to_hz ? hz : 0;
    }
    void unmount() override
    {
        unmounts++;
        file_was_there = file_was_there || file.is_there();
        mounted_hz = 0;
    }

    bool can_see = true, is_in = true;
    uint32_t works_up_to_hz = UINT32_MAX, usual_hz = 4000000;
    CardKind what_kind = CardKind::Sdhc;
    uint64_t how_large = 32000000000;
    uint32_t mounted_hz = 0;
    FakeTestFile file;

    Speeds tries;
    int unmounts = 0, sectors_read = 0;
    bool file_was_there = false;                    /* at an unmount: too late to remove it */
    bool asked_blindly = false;
};
