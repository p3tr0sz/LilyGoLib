/**
 * @file  card_slot_sim.cpp
 * @brief The slot of the simulator: the card is a folder, and what is wrong with it a test says (SimulatedCard in
 *        storage.h). It takes its time on the UI thread, as the real one.
 */
#ifndef ARDUINO
#include "../card_slot.h"
#include "../card_test_file.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <thread>

#include <sys/stat.h>
#include <sys/statvfs.h>

namespace {

constexpr uint32_t USUAL_SPEED_HZ = 4000000;            /* as the watch */
constexpr uint32_t FASTEST_CLOCK_HZ = 20000000;         /* what the watch makes of all above */
constexpr uint64_t CARD_BYTES = uint64_t{ 30436 } * 1024 * 1024;
constexpr CardSpace STORED_SPACE{ CARD_BYTES, uint64_t{ 12700 } * 1024 * 1024 };

const char *folder_of_card()
{
    const char *told = getenv("TWATCH_SIM_SD");
    return told && *told ? told : "sim_sd";
}

void take(uint32_t ms)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

class SimulatedTestFile final : public SpeedTestFile {
public:
    FileStep create(uint8_t *block, size_t bytes, uint32_t test) override
    {
        blocks_ = 0;
        if (simulated_card().room_blocks == 0) return FileStep::Full;
        return file_.create(block, bytes, test);
    }

    bool open_to_write() override { return file_.open_to_write(); }
    bool open_to_read(uint32_t from) override { return file_.open_to_read(from); }

    FileStep write(const uint8_t *block, size_t bytes) override
    {
        take(simulated_card().block_ms);
        if (++blocks_ >= simulated_card().room_blocks) return FileStep::Full;
        return file_.write(block, bytes);
    }

    bool read(uint8_t *block, size_t bytes) override
    {
        take(simulated_card().block_ms);
        return simulated_card().can_be_read && file_.read(block, bytes);
    }

    bool close() override { return file_.close(); }
    void remove() override { file_.remove(); }
    void forget() override { file_.forget(); }
    bool is_there() const override { return file_.is_there(); }

private:
    CardTestFile file_{ folder_of_card() };
    uint32_t blocks_ = 0;                               /* beside the first one */
};

class SimulatedSlot final : public CardSlot {
public:
    bool can_see_card() const override { return true; }
    bool has_card() override { return simulated_card().is_in; }
    bool is_mounted() override { return mounted_hz_ > 0; }
    std::optional<bool> is_mounted_now() override { return is_mounted(); }
    CardKind kind() override { return CardKind::Sdhc; }
    uint64_t bytes() override { return CARD_BYTES; }

    std::optional<CardSpace> space() override
    {
        struct statvfs disk;
        if (statvfs(folder_of_card(), &disk) != 0) return std::nullopt;
        return CardSpace{ uint64_t{ disk.f_blocks } * disk.f_frsize, uint64_t{ disk.f_bavail } * disk.f_frsize };
    }

    /* Not of the computer's disk as above: a picture of the app is the same tomorrow. */
    std::optional<CardSpace> space_if_known() override
    {
        if (!simulated_card().has_free_count) return std::nullopt;
        return STORED_SPACE;
    }

    std::optional<uint32_t> bus_speed_hz() override { return std::min(mounted_hz_, FASTEST_CLOCK_HZ); }
    SpeedTestFile &speed_test_file() override { return speed_test_file_; }
    uint32_t usual_speed_hz() const override { return USUAL_SPEED_HZ; }

    bool mount_at(uint32_t hz) override
    {
        if (simulated_card().is_in_use) return false;
        take(simulated_card().try_ms);
        mounted_hz_ = simulated_card().is_in && hz <= simulated_card().works_up_to_hz ? hz : 0;
        if (mounted_hz_ > 0) mkdir(folder_of_card(), 0775);
        return true;
    }

    bool unmount() override
    {
        if (mounted_hz_ > 0 && simulated_card().is_in_use) return false;
        mounted_hz_ = 0;
        return true;
    }

private:
    SimulatedTestFile speed_test_file_;
    uint32_t mounted_hz_ = 0;                           /* 0: not mounted */
};

}   // namespace

SimulatedCard &simulated_card()
{
    static SimulatedCard card;
    return card;
}

static SimulatedSlot &simulated_slot()
{
    static SimulatedSlot slot;
    return slot;
}

void take_out_simulated_card()
{
    simulated_card().is_in = simulated_card().is_in_use = false;
    simulated_slot().unmount();
}

CardSlot &card_slot() { return simulated_slot(); }
#endif
