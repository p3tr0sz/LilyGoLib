/**
 * @file  on_card.h
 * @brief The work of the app on a fake card, for the host tests.
 */
#pragma once

#include "apps/sd-card/application/card_work.h"
#include "core/app/tests/fake_app_memory.h"
#include "fake_card.h"

namespace sd_card {

inline constexpr auto BUFFERS = declared_buffers(TEST_BLOCK);
inline constexpr int MANY_STEPS = 500;

/* The work on a card, which is still there when that has gone. */
struct OnCard {
    explicit OnCard(const FakeCard &with = FakeCard()) : card(with) { work.emplace(card, fake_clock, memory); }

    CardWork *operator->() { return &*work; }
    void step_to_the_end()
    {
        for (int i = 0; i < MANY_STEPS && work->has_next_step(); i++) work->step();
    }
    /* Until the half that writes is over. */
    void step_until_it_reads()
    {
        for (int i = 0; i < MANY_STEPS && card.file.reads == 0; i++) work->step();
    }

    FakeCard card;
    const FakeAppMemory memory{ BUFFERS };
    std::optional<CardWork> work;
};

inline bool is_status(OnCard &on, TestStatus status) { return on->test().status == status; }

}   // namespace sd_card
