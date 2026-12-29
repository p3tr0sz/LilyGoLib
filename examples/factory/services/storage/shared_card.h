/**
 * @file  shared_card.h
 * @brief The one card for all who ask for it (storage.h), and why it is not mounted.
 */
#pragma once

#include "card_slot.h"

class SharedCard final : public CardStorage {
public:
    explicit SharedCard(CardSlot &slot) : slot_(slot) {}
    SharedCard(const SharedCard &) = delete;
    SharedCard &operator=(const SharedCard &) = delete;

    CardState look() override;
    std::optional<uint32_t> bus_speed_hz() override;
    std::optional<CardSpace> space() override;
    std::optional<CardSpace> space_if_known() override;
    void unmount() override;
    CardState keep_mounted() override;

    uint32_t usual_speed_hz() const override { return slot_.usual_speed_hz(); }
    void begin_mount() override { mounts_under_way_++; }
    void mount_at(uint32_t hz) override;
    void end_mount(bool has_failed) override;
    SpeedTestFile &speed_test_file() override { return slot_.speed_test_file(); }

private:
    enum class WhyNot : uint8_t { NotTried, ByPerson, Failed };

    bool can_read_sectors();

    CardSlot &slot_;
    WhyNot why_not_mounted_ = WhyNot::NotTried;     /* of the card that is in now */
    int mounts_under_way_ = 0;
};
