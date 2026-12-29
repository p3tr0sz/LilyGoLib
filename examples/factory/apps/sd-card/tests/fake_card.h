/**
 * @file  fake_card.h
 * @brief A card that does what the test says, and the file of a speed test on it. Time passes only inside them.
 */
#pragma once

#include "services/storage/storage.h"

#include <algorithm>
#include <functional>
#include <vector>

namespace sd_card {

inline uint32_t &fake_ms()
{
    static uint32_t now_ms = 0;
    return now_ms;
}

inline uint32_t fake_clock() { return fake_ms(); }

class FakeTestFile final : public SpeedTestFile {
public:
    FileStep create(uint8_t *, size_t, uint32_t) override
    {
        if (before_it_is_made) before_it_is_made();
        is_on_card = when_created == FileStep::Ok;
        return when_created;
    }
    bool open_to_write() override { return is_on_card; }
    bool open_to_read(uint32_t) override { return is_on_card; }
    FileStep write(const uint8_t *, size_t) override
    {
        fake_ms() += block_ms;
        return ++writes == bad_write ? how_bad : FileStep::Ok;
    }
    bool read(uint8_t *, size_t) override
    {
        fake_ms() += block_ms;
        if (before_a_read) before_a_read(reads);
        return ++reads != bad_read;
    }
    bool close() override { return true; }
    void remove() override
    {
        removes += is_on_card;
        is_on_card = false;
    }
    void forget() override { is_on_card = false; }
    bool is_there() const override { return is_on_card; }

    uint32_t block_ms = 10;                                 /* 400 KB/s */
    FileStep when_created = FileStep::Ok, how_bad = FileStep::Failed;
    int bad_write = 0, bad_read = 0;                        /* which one goes wrong, from 1; 0: none */

    std::function<void()> before_it_is_made;
    std::function<void(int reads)> before_a_read;           /* how many there were */
    bool is_on_card = false;
    int writes = 0, reads = 0, removes = 0;
};

/* In the slot and good, but not mounted. */
class FakeCard final : public CardStorage {
public:
    CardState look() override
    {
        if (!is_in) {
            file.forget();
            mounted_hz = 0;
            has_failed = false;
        }
        if (mounted_hz > 0) has_failed = false;
        looks++;
        if (doubts > 0) doubts--;
        CardState now;
        now.slot = is_in ? SlotState::HasCard : when_empty;
        now.is_mounted = mounted_hz > 0;
        now.has_failed = has_failed;
        if (now.is_mounted) {
            now.kind = CardKind::Sdhc;
            now.bytes = bytes;
        }
        return now;
    }
    void poll() override                                    /* as in the loop of the watch: whoever doubted, it is gone */
    {
        if (doubts == 0) return;
        doubts = 0;
        is_in = false;
        mounted_hz = 0;
    }
    bool may_be_gone() const override { return doubts > 0; }
    std::optional<uint32_t> bus_speed_hz() override
    {
        reads_of_details++;
        return tells_speed ? std::optional<uint32_t>(std::min<uint32_t>(mounted_hz, 20000000)) : std::nullopt;
    }
    std::optional<CardSpace> space() override
    {
        counts++;
        return CardSpace{ bytes, free_bytes };
    }
    std::optional<CardSpace> space_if_known() override
    {
        return knows_space ? std::optional<CardSpace>({ bytes, free_bytes }) : std::nullopt;
    }
    bool unmount() override
    {
        mounted_hz = 0;
        return true;
    }
    CardState keep_mounted() override { return look(); }
    uint32_t usual_speed_hz() const override { return 4000000; }
    void begin_mount() override { mounts_under_way++; }
    bool mount_at(uint32_t hz) override
    {
        if (before_a_try) before_a_try(hz);
        tries.push_back(hz);
        mounted_hz = is_in && hz <= works_up_to_hz ? hz : 0;
        return true;
    }
    void end_mount(bool is_failure) override
    {
        mounts_under_way--;
        if (is_failure) has_failed = true;                  /* one that was left or had success says nothing */
    }
    SpeedTestFile &speed_test_file() override { return file; }

    bool is_in = true, tells_speed = true, knows_space = true;
    SlotState when_empty = SlotState::Empty;                /* or Unknown, on a board that cannot see it */
    uint32_t works_up_to_hz = UINT32_MAX;
    uint64_t bytes = uint64_t{ 30436 } * 1024 * 1024, free_bytes = uint64_t{ 12700 } * 1024 * 1024;
    uint32_t mounted_hz = 0;
    FakeTestFile file;

    std::function<void(uint32_t hz)> before_a_try;
    std::vector<uint32_t> tries;
    bool has_failed = false;
    int doubts = 0;                                         /* looks from now on until it is known whether it is gone */
    int mounts_under_way = 0, reads_of_details = 0, counts = 0, looks = 0;
};

inline FakeCard a_mounted_card()
{
    FakeCard card;
    card.mounted_hz = 4000000;
    return card;
}

inline FakeCard a_dead_card()
{
    FakeCard card;
    card.works_up_to_hz = 0;
    return card;
}

}   // namespace sd_card
