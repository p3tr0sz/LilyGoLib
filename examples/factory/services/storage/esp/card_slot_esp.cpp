/**
 * @file  card_slot_esp.cpp
 * @brief The slot on the watch: the SD library of Arduino, on a bus that the radio, NFC and on some boards the display use
 *        too. A board without a slot has one that is always empty.
 *
 * Others mount the card past this file, always at its usual speed: the board library when the watch starts and after each
 * light sleep, and hal_interface.cpp before it lists music, if the card is not mounted or does not answer. So nothing about
 * the card is remembered here.
 */
#ifdef ARDUINO
#include "../card_slot.h"
#include "../card_test_file.h"
#include "../fat_space.h"

#include "hal_interface.h"

#include <LilyGoLib.h>
#include <LilyGoLog.h>
#include <SD.h>
#include <SPI.h>

/* As in the board library (src/), which has them in its .cpp files. */
#ifndef LILYGO_WATCH_ULTRA_SD_SPI_FREQ
#define LILYGO_WATCH_ULTRA_SD_SPI_FREQ  4000000U
#endif
#ifndef LILYGO_WATCH_SD_SPI_FREQ
#define LILYGO_WATCH_SD_SPI_FREQ        4000000U
#endif
#ifndef LILYGO_LORA_PAGER_SD_SPI_FREQ
#define LILYGO_LORA_PAGER_SD_SPI_FREQ   40000000U
#endif
#ifndef LILYGO_DECK_V2_SD_SPI_FREQ
#define LILYGO_DECK_V2_SD_SPI_FREQ      40000000U
#endif
#ifndef LILYGO_TDECK_SD_SPI_FREQ
#define LILYGO_TDECK_SD_SPI_FREQ        800000U
#endif

namespace {

#if !defined(HAS_SD_CARD_SOCKET)
constexpr uint32_t USUAL_SPEED_HZ = 0;
#elif defined(ARDUINO_T_WATCH_S3_ULTRA)
constexpr uint32_t USUAL_SPEED_HZ = LILYGO_WATCH_ULTRA_SD_SPI_FREQ;
#elif defined(ARDUINO_T_LORA_PAGER)
constexpr uint32_t USUAL_SPEED_HZ = LILYGO_LORA_PAGER_SD_SPI_FREQ;
#elif defined(ARDUINO_T_DECK_V2)
constexpr uint32_t USUAL_SPEED_HZ = LILYGO_DECK_V2_SD_SPI_FREQ;
#elif defined(ARDUINO_T_DECK)
constexpr uint32_t USUAL_SPEED_HZ = LILYGO_TDECK_SD_SPI_FREQ;
#elif defined(ARDUINO_TWATCH_BASE)
constexpr uint32_t USUAL_SPEED_HZ = LILYGO_WATCH_SD_SPI_FREQ;
#else
constexpr uint32_t USUAL_SPEED_HZ = 0;
#endif

#if defined(HAS_SD_CARD_SOCKET)

constexpr uint32_t BUS_WAIT_MS = 100;           /* for the lock of the bus */

class CardSectors final : public SectorReader {
public:
    bool read(uint32_t number, Sector &sector) override
    {
        if (!instance.lockSPI(pdMS_TO_TICKS(BUS_WAIT_MS))) return false;
        const bool is_read = SD.readRAW(sector.data(), number);
        instance.unlockSPI();
        return is_read;
    }
};

class BoardSlot final : public CardSlot {
public:
    bool can_see_card() const override
    {
#if defined(EXPANDS_SD_DET) || defined(TCA_DIR_SD_DETECT)
        return true;
#else
        return false;
#endif
    }

    bool has_card() override
    {
#if defined(EXPANDS_SD_DET)
        instance.io.pinMode(EXPANDS_SD_DET, INPUT);
        return instance.io.digitalRead(EXPANDS_SD_DET) == LOW;
#elif defined(TCA_DIR_SD_DETECT)
#if defined(USING_INPUT_DEV_KEYBOARD)
        if (hw_get_device_online() & HW_KEYBOARD_ONLINE) {
            instance.kb.pinMode(TCA_DIR_SD_DETECT, INPUT_PULLUP);
            return instance.kb.digitalRead(TCA_DIR_SD_DETECT) == LOW;
        }
#endif
        return hw_is_sd_insert();               /* nothing sees the slot now, so only a mounted card is known */
#else
        return false;
#endif
    }

    bool is_mounted() override { return hw_is_sd_insert(); }

    std::optional<bool> is_mounted_now() override
    {
        if (!instance.lockSPI(0)) return std::nullopt;
        instance.unlockSPI();
        return is_mounted();
    }

    CardKind kind() override
    {
        switch (SD.cardType()) {
        case CARD_MMC:  return CardKind::Mmc;
        case CARD_SD:   return CardKind::Sdsc;
        case CARD_SDHC: return CardKind::Sdhc;
        default:        return CardKind::Unknown;
        }
    }

    uint64_t bytes() override { return SD.cardSize(); }

    std::optional<CardSpace> space() override
    {
        const uint64_t total = SD.totalBytes();
        if (total == 0) return std::nullopt;            /* the table could not be read */
        return CardSpace{ total, total - SD.usedBytes() };
    }

    std::optional<CardSpace> space_if_known() override
    {
        CardSectors sectors;
        const FatSpace found = fat_space(sectors);
        if (found.count == FreeCount::SoonCounted) return space();
        if (found.count == FreeCount::Unknown) return std::nullopt;
        return found.space;
    }

    /* The bus keeps the clock of its last transfer, so with the lock held it is that of the card. */
    std::optional<uint32_t> bus_speed_hz() override
    {
#if defined(ARDUINO_TWATCH_BASE)
        return std::nullopt;                    /* its card has a bus of its own, which the library shows to nobody */
#else
        if (!instance.lockSPI(pdMS_TO_TICKS(BUS_WAIT_MS))) return std::nullopt;
        Sector sector;
        const bool is_read = SD.readRAW(sector.data(), 0);
        const uint32_t divider = SPI.getClockDivider();
        instance.unlockSPI();
        if (!is_read) return std::nullopt;
        return spiClockDivToFrequency(divider);
#endif
    }

    SpeedTestFile &speed_test_file() override { return speed_test_file_; }
    uint32_t usual_speed_hz() const override { return USUAL_SPEED_HZ; }

    bool mount_at(uint32_t hz) override
    {
        if (hw_get_device_online() & HW_SD_UNAVAILABLE) {
            LILYGO_LOG_PRINTLN("[SD] mount skipped, unavailable with detected hardware");
            return true;
        }
        if (!instance.lockSPI(pdMS_TO_TICKS(BUS_WAIT_MS))) return false;
        instance.unlockSPI();                   /* installSD() takes it itself, and does not say which of the two failed */
        const bool is_mounted = instance.installSD(hz);
        LILYGO_LOG_PRINTF("[SD] mount %s, freq:%lu\n", is_mounted ? "success" : "failed", (unsigned long)hz);
        return true;
    }

    bool unmount() override
    {
        LILYGO_LOG_PRINTLN("[SD] unmount requested");
#if defined(ARDUINO_TWATCH_BASE)
        SD.end();
        return true;
#else
        return instance.uninstallSD(pdMS_TO_TICKS(BUS_WAIT_MS));
#endif
    }

private:
    CardTestFile speed_test_file_{ "/sd" };
};

#else

class BoardSlot final : public CardSlot {
public:
    bool can_see_card() const override { return true; }
    bool has_card() override { return false; }
    bool is_mounted() override { return false; }
    std::optional<bool> is_mounted_now() override { return false; }
    CardKind kind() override { return CardKind::Unknown; }
    uint64_t bytes() override { return 0; }
    std::optional<CardSpace> space() override { return std::nullopt; }
    std::optional<CardSpace> space_if_known() override { return std::nullopt; }
    std::optional<uint32_t> bus_speed_hz() override { return std::nullopt; }
    SpeedTestFile &speed_test_file() override { return speed_test_file_; }
    uint32_t usual_speed_hz() const override { return USUAL_SPEED_HZ; }
    bool mount_at(uint32_t) override { return true; }
    bool unmount() override { return true; }

private:
    CardTestFile speed_test_file_{ "/sd" };
};

#endif

}   // namespace

CardSlot &card_slot()
{
    static BoardSlot slot;
    return slot;
}
#endif
