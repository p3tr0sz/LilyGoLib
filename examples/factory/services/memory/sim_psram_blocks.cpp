/**
 * @file  sim_psram_blocks.cpp
 * @brief Blocks of the simulator's PSRAM (sim_psram_blocks.h).
 */
#ifndef ARDUINO

#include "sim_psram_blocks.h"

#include <cstdlib>
#include <cstring>

namespace {

constexpr size_t STEP = 4;

/* In front of every block. As strictly aligned as what malloc() gives, so that the block behind it is too. */
struct alignas(std::max_align_t) Header {
    size_t room;
    SimPsram::Place place;
};

Header *header_of(void *block)
{
    return static_cast<Header *>(block) - 1;
}

/* A size that cannot be rounded up stays as it is: there is no room for it either way. */
size_t room_for(size_t bytes)
{
    return bytes > SIZE_MAX - STEP ? bytes : (bytes + STEP - 1) / STEP * STEP;
}

}   // namespace

void *SimPsramBlocks::take(size_t bytes)
{
    if (!bytes) return nullptr;
    const size_t room = room_for(bytes);
    const SimPsram::Place place = psram_.take(room);
    if (place == SimPsram::Place::Nowhere) return nullptr;
    Header *const header = static_cast<Header *>(malloc(sizeof(Header) + room));
    if (!header) abort();           /* the desktop's memory is not what is being simulated */
    *header = { room, place };
    count_++;
    bytes_ += room;
    return header + 1;
}

void SimPsramBlocks::give_back(void *block)
{
    if (!block) return;
    Header *const header = header_of(block);
    psram_.give_back(header->room, header->place);
    count_--;
    bytes_ -= header->room;
    ::free(header);
}

void *SimPsramBlocks::resize(void *block, size_t bytes)
{
    if (!block) return take(bytes);
    if (!bytes) {
        give_back(block);
        return nullptr;
    }
    Header *const header = header_of(block);
    const size_t room = room_for(bytes);
    if (room <= header->room) {
        psram_.give_back(header->room - room, header->place);
        bytes_ -= header->room - room;
        header->room = room;
        return block;
    }
    void *const moved = take(bytes);
    if (!moved) return nullptr;
    memcpy(moved, block, header->room);
    give_back(block);
    return moved;
}

#endif /* !ARDUINO */
