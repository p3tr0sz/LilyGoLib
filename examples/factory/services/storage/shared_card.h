/**
 * @file  shared_card.h
 * @brief The one card for all who ask for it (storage.h), and why it is not mounted.
 */
#pragma once

#include "card_slot.h"

#include "core/time/elapsed_time.h"

class SharedCard final : public CardStorage {
public:
    SharedCard(CardSlot &slot, Clock clock) : slot_(slot), clock_(clock) {}
    SharedCard(const SharedCard &) = delete;
    SharedCard &operator=(const SharedCard &) = delete;

    CardState look() override;
    void poll() override;
    bool may_be_gone() const override { return may_be_gone_; }
    std::optional<uint32_t> bus_speed_hz() override;
    std::optional<CardSpace> space() override;
    std::optional<CardSpace> space_if_known() override;
    bool unmount() override;
    CardState keep_mounted() override;

    uint32_t usual_speed_hz() const override { return slot_.usual_speed_hz(); }
    void begin_mount() override { mounts_under_way_++; }
    bool mount_at(uint32_t hz) override;
    void end_mount(bool has_failed) override;
    SpeedTestFile &speed_test_file() override { return slot_.speed_test_file(); }

private:
    enum class WhyNot : uint8_t { NotTried, ByPerson, Failed };

    bool can_read_sectors();

    /* From the end of one read of the pin to the start of the next that must agree with it. One read is two transfers, each
     * given up after 50 ms when the bus does not answer, and one fault can last for several reads. */
    static constexpr uint32_t SURE_AFTER_MS = 500;

    /* When nobody has looked for longer than this, two bad reads have nothing to do with each other. */
    static constexpr uint32_t DOUBT_LASTS_MS = 5000;

    CardState look_at_slot(bool is_mounted);
    bool is_mounted_card_gone(uint32_t read_began_ms);
    bool can_use_card();

    CardSlot &slot_;
    const Clock clock_;
    WhyNot why_not_mounted_ = WhyNot::NotTried;     /* of the card that is in now */
    int mounts_under_way_ = 0;
    bool may_be_gone_ = false;
    ElapsedTime since_first_doubt_;
};
