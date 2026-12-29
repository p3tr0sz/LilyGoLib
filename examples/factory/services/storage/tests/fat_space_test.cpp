#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  fat_space_test.cpp
 * @brief Host tests for the free space that is stored on a card: whose count it is, and when there is none to trust.
 */
#include "tools/host_test.h"

#include "services/storage/fat_space.h"

#include <cstring>
#include <map>

namespace {

void put(Sector &sector, size_t at, size_t bytes, uint32_t number)
{
    for (size_t i = 0; i < bytes; i++) sector[at + i] = static_cast<uint8_t>(number >> (8 * i));
}

struct Card : SectorReader {
    bool read(uint32_t number, Sector &sector) override
    {
        reads++;
        if (number == bad_sector) return false;
        sector = sectors[number];
        return true;
    }

    /* A volume with this many clusters of 64 sectors. FAT32 as SD cards are sold: the table is a field of 32 bits. */
    void put_fat32(uint32_t at, uint32_t clusters, uint32_t free_clusters)
    {
        Sector &first = begin_volume(at);
        put(first, 14, 2, 32);
        put(first, 32, 4, 32 + 2 * TABLE_SECTORS + clusters * 64 + 63);     /* the rest is less than a cluster */
        put(first, 36, 4, TABLE_SECTORS);
        put(first, 48, 2, 1);
        Sector &count = sectors[at + 1];
        put(count, 0, 4, 0x41615252);
        put(count, 484, 4, 0x61417272);
        put(count, 488, 4, free_clusters);
        put(count, 510, 2, 0xAA55);
    }

    void put_fat16(uint32_t at, uint32_t clusters)
    {
        Sector &first = begin_volume(at);
        put(first, 14, 2, 1);
        put(first, 17, 2, 512);
        put(first, 22, 2, 256);
        put(first, 32, 4, 1 + 2 * 256 + 32 + clusters * 64);
    }

    void put_parts(uint32_t first, uint32_t second)
    {
        put(sectors[0], 446 + 8, 4, first);
        put(sectors[0], 446 + 16 + 8, 4, second);
        put(sectors[0], 510, 2, 0xAA55);
    }

    static constexpr uint32_t TABLE_SECTORS = 7600;

    std::map<uint32_t, Sector> sectors;             /* what is not there reads as zeros */
    uint32_t bad_sector = UINT32_MAX;
    int reads = 0;

private:
    Sector &begin_volume(uint32_t at)
    {
        Sector &first = sectors[at];
        first[0] = 0xEB;
        put(first, 11, 2, 512);
        first[13] = 64;
        first[16] = 2;
        put(first, 510, 2, 0xAA55);
        return first;
    }
};

struct PartitionedCard : Card {
    PartitionedCard()
    {
        put_parts(8192, 0);
        put_fat32(8192, 970000, 400000);
    }
    Sector &first() { return sectors[8192]; }
    Sector &count() { return sectors[8193]; }
};

FreeCount count_of(SectorReader &card) { return fat_space(card).count; }

}   // namespace

TEST(fat_space_is_the_stored_one_of_the_first_part)
{
    PartitionedCard card;
    const FatSpace found = fat_space(card);
    EXPECT_TRUE(found.count == FreeCount::Stored);
    EXPECT_EQ(found.space.total, uint64_t{ 970000 } * 32768);
    EXPECT_EQ(found.space.free, uint64_t{ 400000 } * 32768);
    EXPECT_EQ(card.reads, 3);
}

TEST(fat_space_of_a_card_without_parts)
{
    Card card;
    card.put_fat32(0, 970000, 0);
    const FatSpace found = fat_space(card);
    EXPECT_TRUE(found.count == FreeCount::Stored);
    EXPECT_EQ(found.space.free, 0u);                        /* full is an answer, too */
    EXPECT_EQ(card.reads, 2);
}

TEST(fat_space_takes_the_first_part_that_is_fat)
{
    Card card;
    card.put_parts(2048, 8192);
    card.sectors[2048] = {};
    card.put_fat32(8192, 970000, 1);
    EXPECT_EQ(fat_space(card).space.free, 32768u);
    card.put_fat32(2048, 970000, 2);
    EXPECT_EQ(fat_space(card).space.free, 65536u);
    card.bad_sector = 2048;
    EXPECT_EQ(fat_space(card).space.free, 32768u);
}

TEST(fat_space_is_not_known_when_the_stored_count_cannot_be_right)
{
    PartitionedCard card;
    put(card.count(), 488, 4, UINT32_MAX);                  /* as written by who does not know it */
    EXPECT_TRUE(count_of(card) == FreeCount::Unknown);
    put(card.count(), 488, 4, 970001);
    EXPECT_TRUE(count_of(card) == FreeCount::Unknown);
    put(card.count(), 488, 4, 970000);                      /* an empty card */
    EXPECT_TRUE(count_of(card) == FreeCount::Stored);
}

TEST(fat_space_is_not_known_without_the_sector_of_the_count)
{
    for (const size_t mark_at : { size_t{ 0 }, size_t{ 484 }, size_t{ 510 } }) {
        PartitionedCard card;
        card.count()[mark_at] ^= 1;
        EXPECT_TRUE(count_of(card) == FreeCount::Unknown);
    }
    PartitionedCard card;
    card.bad_sector = 8193;
    EXPECT_TRUE(count_of(card) == FreeCount::Unknown);
    card.bad_sector = UINT32_MAX;
    put(card.first(), 48, 2, 0xFFFF);                       /* it says that it has none */
    card.reads = 0;
    EXPECT_TRUE(count_of(card) == FreeCount::Unknown);
    EXPECT_EQ(card.reads, 2);
}

TEST(fat_space_of_a_small_card_is_soon_counted)
{
    Card card;
    card.put_parts(135, 0);
    card.put_fat16(135, 60000);
    EXPECT_TRUE(count_of(card) == FreeCount::SoonCounted);
    card.put_fat16(135, 0xFFF5);
    EXPECT_TRUE(count_of(card) == FreeCount::SoonCounted);
    card.put_fat32(135, 0xFFF6, 7);                         /* one more, and it is of the other kind */
    EXPECT_EQ(fat_space(card).space.free, 7 * 32768u);
}

TEST(fat_space_is_not_known_of_what_is_not_fat)
{
    Card card;
    EXPECT_TRUE(count_of(card) == FreeCount::Unknown);      /* never formatted */
    EXPECT_EQ(card.reads, 1);
    card.put_parts(0, 0);
    EXPECT_TRUE(count_of(card) == FreeCount::Unknown);
    EXPECT_EQ(card.reads, 2);
    card.put_parts(8192, 0);
    memcpy(card.sectors[8192].data(), "\xEB\x76\x90" "EXFAT   ", 11);       /* its other numbers are 0 */
    put(card.sectors[8192], 510, 2, 0xAA55);
    EXPECT_TRUE(count_of(card) == FreeCount::Unknown);
    card.bad_sector = 0;
    EXPECT_TRUE(count_of(card) == FreeCount::Unknown);
}

TEST(fat_space_does_not_believe_a_volume_with_impossible_numbers)
{
    const struct { size_t at, bytes; uint32_t number; } WRONG[] = {
        { 0, 1, 0 }, { 11, 2, 4096 }, { 13, 1, 0 }, { 13, 1, 48 }, { 14, 2, 0 }, { 16, 1, 0 }, { 16, 1, 3 },
        { 32, 4, 32 + 2 * Card::TABLE_SECTORS }, { 36, 4, UINT32_MAX }, { 510, 2, 0 },
    };
    for (const auto &wrong : WRONG) {
        PartitionedCard card;
        put(card.first(), wrong.at, wrong.bytes, wrong.number);
        EXPECT_TRUE(count_of(card) == FreeCount::Unknown);
    }
}
#endif
