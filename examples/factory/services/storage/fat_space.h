/**
 * @file  fat_space.h
 * @brief How much room a FAT card has, without counting: a card of the FAT32 kind has its count of free clusters stored.
 *
 * The driver uses the same count, and has it on the card whenever no file is being written. Only when it is missing or
 * wrong does the driver count itself, which it does without asking and which takes 10 s with a large card. Nobody but this
 * says beforehand whether it would.
 */
#pragma once

#include "storage.h"

#include <array>

typedef std::array<uint8_t, 512> Sector;

class SectorReader {
public:
    virtual bool read(uint32_t number, Sector &sector) = 0;

protected:
    ~SectorReader() = default;
};

enum class FreeCount : uint8_t {
    Unknown,            /* not stored, or not a FAT card: only counting could tell */
    Stored,
    SoonCounted,        /* FAT12 and FAT16 have none stored, but their table is 256 sectors at most */
};

struct FatSpace {
    FreeCount count = FreeCount::Unknown;
    CardSpace space{ 0, 0 };                        /* only when Stored */
};

FatSpace fat_space(SectorReader &card);             /* reads six sectors at most */
