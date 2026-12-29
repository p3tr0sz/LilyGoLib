#include "fat_space.h"

#include <optional>

namespace {

constexpr uint32_t SECTOR_BYTES = 512;
constexpr uint32_t MOST_CLUSTERS_OF_FAT16 = 0xFFF5;         /* as the driver draws the line */
constexpr size_t END_MARK_AT = 510;
constexpr uint32_t END_MARK = 0xAA55;

struct Volume {
    uint32_t first_sector, clusters, sectors_per_cluster;
    uint32_t count_sector;                                  /* 0: it has none */
};

uint32_t number_at(const Sector &sector, size_t at, size_t bytes)
{
    uint32_t number = 0;
    for (size_t i = bytes; i > 0; i--) number = number << 8 | sector[at + i - 1];
    return number;
}

bool has_end_mark(const Sector &sector) { return number_at(sector, END_MARK_AT, 2) == END_MARK; }

/* The older kinds have a field of 16 bits, and those that need more leave it 0 and have another one. */
uint32_t short_or_long(const Sector &sector, size_t short_at, size_t long_at)
{
    const uint32_t number = number_at(sector, short_at, 2);
    return number != 0 ? number : number_at(sector, long_at, 4);
}

std::optional<Volume> volume_that_begins_with(const Sector &sector, uint32_t first_sector)
{
    const bool has_jump = sector[0] == 0xEB || sector[0] == 0xE9 || sector[0] == 0xE8;
    if (!has_jump || !has_end_mark(sector) || number_at(sector, 11, 2) != SECTOR_BYTES) return std::nullopt;

    const uint32_t per_cluster = sector[13], reserved = number_at(sector, 14, 2), tables = sector[16];
    const bool is_power_of_two = per_cluster != 0 && (per_cluster & (per_cluster - 1)) == 0;
    if (!is_power_of_two || reserved == 0 || tables == 0 || tables > 2) return std::nullopt;

    const uint32_t names_in_root = number_at(sector, 17, 2);
    const uint64_t before_files = reserved + uint64_t{ tables } * short_or_long(sector, 22, 36) + names_in_root / 16;
    const uint32_t all = short_or_long(sector, 19, 32);
    if (all <= before_files) return std::nullopt;

    const uint32_t clusters = static_cast<uint32_t>(all - before_files) / per_cluster;
    const bool has_count = clusters > MOST_CLUSTERS_OF_FAT16 && number_at(sector, 48, 2) == 1;
    return Volume{ first_sector, clusters, per_cluster, has_count ? first_sector + 1 : 0 };
}

/* The one that the driver mounts: the whole card, or the first of its four parts that is FAT. */
std::optional<Volume> find_volume(SectorReader &card, Sector &sector)
{
    if (!card.read(0, sector)) return std::nullopt;
    if (const std::optional<Volume> whole = volume_that_begins_with(sector, 0)) return whole;
    if (!has_end_mark(sector)) return std::nullopt;
    std::array<uint32_t, 4> parts;
    for (size_t i = 0; i < parts.size(); i++) parts[i] = number_at(sector, 446 + 16 * i + 8, 4);
    for (const uint32_t first_sector : parts) {
        if (first_sector == 0 || !card.read(first_sector, sector)) continue;
        if (const std::optional<Volume> part = volume_that_begins_with(sector, first_sector)) return part;
    }
    return std::nullopt;
}

std::optional<uint32_t> stored_count(SectorReader &card, const Volume &volume, Sector &sector)
{
    if (volume.count_sector == 0 || !card.read(volume.count_sector, sector)) return std::nullopt;
    const bool is_count_sector = has_end_mark(sector) && number_at(sector, 0, 4) == 0x41615252 &&
                                 number_at(sector, 484, 4) == 0x61417272;
    const uint32_t free_clusters = number_at(sector, 488, 4);       /* all bits set: not known */
    if (!is_count_sector || free_clusters > volume.clusters) return std::nullopt;
    return free_clusters;
}

}   // namespace

FatSpace fat_space(SectorReader &card)
{
    Sector sector;
    const std::optional<Volume> volume = find_volume(card, sector);
    if (!volume) return {};
    if (volume->clusters <= MOST_CLUSTERS_OF_FAT16) return { FreeCount::SoonCounted, { 0, 0 } };
    const std::optional<uint32_t> free_clusters = stored_count(card, *volume, sector);
    if (!free_clusters) return {};
    const uint64_t cluster_bytes = uint64_t{ volume->sectors_per_cluster } * SECTOR_BYTES;
    return { FreeCount::Stored, { volume->clusters * cluster_bytes, *free_clusters * cluster_bytes } };
}
