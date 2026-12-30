/**
 * @file  lora_radio.h
 * @brief The LoRa radio for an app that exchanges packets of bytes: it listens all the time, except while it sends or looks whether
 *        the channel is free. Nothing here waits for the air: whoever uses it asks poll() every few dozen milliseconds what has
 *        happened. A chip that has stopped to answer holds up the caller for a few seconds, once.
 *
 * Only for the owner of lora_radio_part (core/lifecycle/watch_parts.h). LoRa Hub, LoRaWAN and the desktop's LoRa do not use it
 * yet, they have the functions of hal_interface.h. UI thread only, all of it.
 */
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

struct LoraSettings {
    uint32_t frequency_khz;
    uint16_t bandwidth_khz;
    uint8_t spreading_factor;       /* 5 to 12 */
    uint8_t coding_rate;            /* 5 to 8, for 4/5 to 4/8 */
    uint8_t preamble_symbols;
    uint8_t sync_word;
    int8_t power_dbm;               /* a radio that cannot do that much sends with what it can */
};

constexpr size_t LONGEST_LORA_PACKET = 255;

/* One that was heard whole: the checksum was right, or its header said that it has none. */
struct LoraPacket {
    std::array<uint8_t, LONGEST_LORA_PACKET> bytes;
    size_t length;
    int16_t rssi_dbm;
    int8_t snr_db;
};

enum class LoraEvent : uint8_t {
    Nothing,
    Heard,              /* there may be another one: ask again */
    ChannelFree,        /* the answer to look_at_channel(). It listens again */
    ChannelBusy,
    Sent,               /* and listens again */
    NotSent,            /* the radio did not say in time that it is done */
    Broken,             /* it does not answer, or cannot be made to listen any more, and is off */
};

class LoraRadio {
public:
    /* Listens from now on, with these settings also if it was on already. false: the radio refuses, and is off. */
    virtual bool start(const LoraSettings &settings) = 0;

    /* As other users of the radio expect to find it. Does nothing when it is off. */
    virtual void stop() = 0;

    /* `heard` is only written for LoraEvent::Heard. */
    virtual LoraEvent poll(LoraPacket &heard) = 0;

    /* It is receiving a packet right now: neither of the two below would do any good. */
    virtual bool is_receiving() = 0;

    /* Both end what is going on. false: off, or refused. It listens then, as before. */
    virtual bool look_at_channel() = 0;
    virtual bool send(const uint8_t *bytes, size_t length) = 0;

protected:
    ~LoraRadio() = default;
};

LoraRadio &lora_radio();

/* Who listens while the watch sleeps. Unless `is_needed` says true when the watch falls asleep, the radio sleeps as well. After each
 * packet, and every few minutes, `sleeps_on` is called on the UI thread, with the display off: there are no files, sounds or
 * widgets then. true: the watch sleeps on. false: it wakes. */
struct RadioInSleep {
    bool (*is_needed)();
    bool (*sleeps_on)();
};

/* Does nothing on a board whose sleep cannot keep the radio on: only the T-Watch Ultra's can. */
void keep_lora_radio_on_in_sleep(const RadioInSleep &radio_in_sleep);

/* Has this board one that can do this? In the simulator there always is. */
bool lora_radio_is_there();

#ifndef ARDUINO
/* For POST /api/_dev/lora: another station sends this. false: the radio is off, sends itself, or the packet is empty or too long. */
bool send_to_simulated_lora_radio(const uint8_t *bytes, size_t length, int rssi_dbm, int snr_db);
#endif
