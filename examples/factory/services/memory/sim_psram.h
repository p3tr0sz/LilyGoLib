/**
 * @file  sim_psram.h
 * @brief The simulator's made-up PSRAM: how much of it is free. The memory itself is the desktop's.
 *
 * As a heap looks after some use: one large piece, and small pieces beside it. A small block goes into the small
 * pieces while they have room, so the many small ones of LVGL leave the large piece as it is. Any task.
 *
 * The large piece never gets larger than a test set it: a block taken before that lies elsewhere, and leaves a small
 * piece when it comes back. So a test knows what does not fit, whatever LVGL gives back meanwhile.
 */
#pragma once

#ifndef ARDUINO

#include <atomic>
#include <cstddef>
#include <cstdint>

class SimPsram {
public:
    /* Where a block lies, and where it has to go back to. */
    enum class Place { Nowhere, LargePiece, SmallPieces };

    /* The largest block that fits into the small pieces. */
    static constexpr uint32_t SMALL_BLOCK = 4 * 1024;

    /* `largest`: how much of `free` is in one piece. */
    constexpr SimPsram(uint32_t free, uint32_t largest)
        : whole_large_piece_(pieces_of(free, largest).large), pieces_(pieces_of(free, largest)) {}

    /* From now on. Blocks given back later are added to what is free. */
    void set(uint32_t free, uint32_t largest);

    size_t free() const;
    size_t largest() const;         /* the largest block that there is room for */
    bool has_room(size_t bytes) const { return find_room(bytes, pieces_) != Place::Nowhere; }

    /* Nowhere: there is no piece that large. */
    Place take(size_t bytes);
    void give_back(size_t bytes, Place place);

private:
    /* Changed together. */
    struct Pieces {
        uint32_t large, small;
    };

    static constexpr Pieces pieces_of(uint32_t free, uint32_t largest)
    {
        return { largest < free ? largest : free, largest < free ? free - largest : 0 };
    }
    static Place find_room(size_t bytes, Pieces pieces);

    std::atomic<uint32_t> whole_large_piece_;       /* with nothing taken of it */
    std::atomic<Pieces> pieces_;
};

#endif /* !ARDUINO */
