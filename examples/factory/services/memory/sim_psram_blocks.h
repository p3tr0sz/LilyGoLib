/**
 * @file  sim_psram_blocks.h
 * @brief Blocks of the simulator's PSRAM for code that asks as in C: what ps_malloc(), ps_realloc() and free() are on
 *        the watch. Runs out by the figures of SimPsram, not with the desktop's memory. Any task.
 *
 * A block of the watch's heap has room for a multiple of 4 bytes, and grows in place up to that. Beyond it a block moves
 * here, so for a moment both are taken. The watch does the same unless there happens to be room right behind the
 * block, so what grows here grows there too.
 */
#pragma once

#ifndef ARDUINO

#include "sim_psram.h"

class SimPsramBlocks {
public:
    explicit constexpr SimPsramBlocks(SimPsram &psram) : psram_(psram) {}
    SimPsramBlocks(const SimPsramBlocks &) = delete;
    SimPsramBlocks &operator=(const SimPsramBlocks &) = delete;

    /* nullptr: there is no room, or nothing was asked for. */
    void *take(size_t bytes);

    /* What was in the block stays in it, as far as it fits. nullptr: there is no room and the block is as it was, or 0
     * bytes were asked for and it is given back. Without a block the same as take(). */
    void *resize(void *block, size_t bytes);

    /* Does nothing without a block. */
    void give_back(void *block);

    /* What is taken now. */
    size_t count() const { return count_; }
    size_t bytes() const { return bytes_; }

private:
    SimPsram &psram_;
    std::atomic<size_t> count_{0}, bytes_{0};
};

#endif /* !ARDUINO */
