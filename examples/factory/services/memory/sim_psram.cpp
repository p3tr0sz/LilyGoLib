/**
 * @file  sim_psram.cpp
 * @brief The figures of the simulator's PSRAM (sim_psram.h).
 */
#ifndef ARDUINO

#include "sim_psram.h"

#include <algorithm>

/* In this order: what another task gives back in between is overwritten. */
void SimPsram::set(uint32_t free, uint32_t largest)
{
    const Pieces now = pieces_of(free, largest);
    whole_large_piece_ = now.large;
    pieces_ = now;
}

size_t SimPsram::free() const
{
    const Pieces now = pieces_;
    return (size_t)now.large + now.small;
}

size_t SimPsram::largest() const
{
    const Pieces now = pieces_;
    return std::max(now.large, std::min(now.small, SMALL_BLOCK));
}

SimPsram::Place SimPsram::find_room(size_t bytes, Pieces pieces)
{
    if (bytes <= SMALL_BLOCK && bytes <= pieces.small) return Place::SmallPieces;
    return bytes <= pieces.large ? Place::LargePiece : Place::Nowhere;
}

SimPsram::Place SimPsram::take(size_t bytes)
{
    Pieces was = pieces_;
    for (;;) {
        const Place place = find_room(bytes, was);
        if (place == Place::Nowhere) return place;
        Pieces left = was;
        (place == Place::LargePiece ? left.large : left.small) -= (uint32_t)bytes;
        if (pieces_.compare_exchange_weak(was, left)) return place;
    }
}

void SimPsram::give_back(size_t bytes, Place place)
{
    if (place == Place::Nowhere) return;
    Pieces was = pieces_, more;
    do {
        const uint32_t missing = std::max<uint32_t>(whole_large_piece_, was.large) - was.large;
        const size_t to_large = place == Place::LargePiece ? std::min<size_t>(bytes, missing) : 0;
        const size_t to_small = std::min<size_t>(bytes - to_large, UINT32_MAX - was.small);
        more = { was.large + (uint32_t)to_large, was.small + (uint32_t)to_small };
    } while (!pieces_.compare_exchange_weak(was, more));
}

#endif /* !ARDUINO */
