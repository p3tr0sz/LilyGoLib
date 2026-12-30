/**
 * @file  lora_chip_esp.cpp
 * @brief The SX1262. Its flags are read over SPI instead of waiting for its interrupt: that one belongs to the functions of
 *        hal_interface.h, and setting another one would take it from LoRa Hub. A board with another radio has none here yet.
 */
#ifdef ARDUINO

#include "../lora_chip.h"

#include <LilyGoLib.h>

#include "hal_interface.h"

#include <algorithm>
#include <cmath>
#include <new>

namespace {

#ifdef ARDUINO_LILYGO_LORA_SX1262

constexpr int8_t MOST_POWER_DBM = 22;
constexpr float CURRENT_LIMIT_MA = 140;         /* as in hw_sx1262.cpp */
constexpr uint8_t USUAL_PREAMBLE = 8;           /* what RadioLib starts with; the other users never set it */
constexpr uint8_t CHECKSUM_BYTES = 2;
constexpr uint32_t ANSWERS_WITHIN_MS = 500;     /* RadioLib waits a second for a busy chip, and getIrqFlags() keeps that to itself */

class SpiLock {
public:
    SpiLock() { instance.lockSPI(); }
    ~SpiLock() { instance.unlockSPI(); }
    SpiLock(const SpiLock &) = delete;
    SpiLock &operator=(const SpiLock &) = delete;
};

bool has_worked(int16_t state) { return state == RADIOLIB_ERR_NONE; }

/* RadioLib takes memory for each command. Whoever polls is called by LVGL, which passes no exception on. A command that could not
 * be given for lack of memory has failed like one that the chip refused. */
template <typename Commands> bool have_worked(Commands commands)
{
    const SpiLock lock;
    try {
        return commands();
    } catch (const std::bad_alloc &) {
        return false;
    }
}

class Sx1262Chip final : public LoraChip {
public:
    bool set(const LoraSettings &settings) override
    {
        return have_worked([&] {
            return has_worked(radio.standby()) && set_modem(settings) && set_packets(settings.preamble_symbols)
                   && has_worked(radio.setOutputPower(std::min(settings.power_dbm, MOST_POWER_DBM)))
                   && has_worked(radio.setCurrentLimit(CURRENT_LIMIT_MA));
        });
    }

    /* As hw_set_radio_default(). set() gives up at the first command that a chip does not answer: each takes a second then. */
    void put_back() override
    {
        radio_params_t usual;
        hw_get_radio_params(usual);
        set({ static_cast<uint32_t>(lroundf(usual.freq * 1000)), static_cast<uint16_t>(usual.bandwidth), usual.sf,
              static_cast<uint8_t>(usual.cr), USUAL_PREAMBLE, usual.syncWord, static_cast<int8_t>(usual.power) });
        try {
            int16_t state;
            hw_get_radio_tx_done(state);    /* our interrupts left a mark that LoRa Hub would take for a packet */
        } catch (const std::bad_alloc &) {  /* the mark is gone by then */
        }
    }

    bool listen() override
    {
        return have_worked([] { return has_worked(radio.startReceive()); });
    }

    bool look_at_channel() override
    {
        return have_worked([] { return has_worked(radio.startChannelScan()); });
    }

    bool send(const uint8_t *bytes, size_t length) override
    {
        return have_worked([&] { return has_worked(radio.startTransmit(bytes, length)); });
    }

    /* Without memory to ask there are no signs this time: that is no fault of the chip. */
    std::optional<LoraSigns> signs() override
    {
        uint32_t flags = 0;
        bool has_answered = true;
        have_worked([&] {
            const uint32_t asked_at = millis();
            flags = radio.getIrqFlags();
            return has_answered = millis() - asked_at < ANSWERS_WITHIN_MS;
        });
        if (!has_answered) return std::nullopt;
        return LoraSigns{ (flags & RADIOLIB_SX126X_IRQ_HEADER_VALID) != 0, (flags & RADIOLIB_SX126X_IRQ_RX_DONE) != 0,
                          (flags & RADIOLIB_SX126X_IRQ_CAD_DONE) != 0, (flags & RADIOLIB_SX126X_IRQ_CAD_DETECTED) != 0,
                          (flags & RADIOLIB_SX126X_IRQ_TX_DONE) != 0 };
    }

    bool read(LoraPacket &packet) override
    {
        return have_worked([&] {
            packet.length = std::min(radio.getPacketLength(), packet.bytes.size());
            packet.rssi_dbm = static_cast<int16_t>(radio.getRSSI());
            packet.snr_db = static_cast<int8_t>(radio.getSNR());
            return packet.length > 0 && has_worked(radio.readData(packet.bytes.data(), packet.length));
        });
    }

private:
    static bool set_modem(const LoraSettings &settings)
    {
        return has_worked(radio.setFrequency(settings.frequency_khz / 1000.0f))
               && has_worked(radio.setBandwidth(settings.bandwidth_khz))
               && has_worked(radio.setSpreadingFactor(settings.spreading_factor))
               && has_worked(radio.setCodingRate(settings.coding_rate))
               && has_worked(radio.setSyncWord(settings.sync_word));
    }

    /* All of it: LoRaWAN changes these for its own packets. */
    static bool set_packets(size_t preamble_symbols)
    {
        return has_worked(radio.setPreambleLength(preamble_symbols)) && has_worked(radio.explicitHeader())
               && has_worked(radio.setCRC(CHECKSUM_BYTES)) && has_worked(radio.invertIQ(false));
    }
};

typedef Sx1262Chip BoardChip;

#else

class NoChip final : public LoraChip {
public:
    bool set(const LoraSettings &) override { return false; }
    void put_back() override {}
    bool listen() override { return false; }
    bool look_at_channel() override { return false; }
    bool send(const uint8_t *, size_t) override { return false; }
    std::optional<LoraSigns> signs() override { return std::nullopt; }
    bool read(LoraPacket &) override { return false; }
};

typedef NoChip BoardChip;

#endif

}   // namespace

LoraChip &lora_chip()
{
    static BoardChip chip;
    return chip;
}

void keep_lora_radio_on_in_sleep(const RadioInSleep &radio_in_sleep)
{
#if defined(ARDUINO_T_WATCH_S3_ULTRA) && defined(ARDUINO_LILYGO_LORA_SX1262)
    instance.setRadioInSleep({ radio_in_sleep.is_needed, radio_in_sleep.sleeps_on });
#else
    (void)radio_in_sleep;
#endif
}

#endif /* ARDUINO */
