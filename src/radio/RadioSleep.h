/**
 * @file      RadioSleep.h
 * @brief     Light sleep with a LoRa radio that goes on receiving: how long the device sleeps in one go, what is asked each
 *            time it wakes, and when it stays awake.
 *
 * The device sleeps in pieces. A packet wakes it, and whoever needs the radio looks at the packet with the display still dark.
 * It looks every CHECKED_EVERY_MS too, and soon when the radio has something already: its pin does not rise again then. No
 * hardware in here. Tests: tests/radio_sleep_host_test.cpp.
 */
#pragma once

#include <stdint.h>

enum class WokenBy : uint8_t {
    Nobody,             /**< It could not sleep. */
    Person,             /**< A touch or a button, also when a packet came with it. */
    RadioOrTimer,
};

/** What the board does for it. Everything is called from RadioSleep::run(). */
class RadioSleepBoard
{
public:
    static constexpr uint32_t WITHOUT_TIMER = UINT32_MAX;

    virtual uint64_t nowMs() = 0;                       /**< Goes on in the sleep. */
    virtual bool isRadioNeeded() = 0;
    virtual void turnRadioOff() = 0;
    virtual bool letRadioWake() = 0;                    /**< false: the radio has something already, or it cannot. */
    virtual void letRadioWakeNoMore() = 0;
    virtual WokenBy sleep(uint32_t longestMs) = 0;
    virtual bool canSleepOn() = 0;                      /**< Whoever needs the radio has looked. false: it has something to show. */

protected:
    ~RadioSleepBoard() = default;
};

class RadioSleep
{
public:
    static constexpr uint32_t CHECKED_EVERY_MS = 10 * 60 * 1000;
    static constexpr uint32_t LOOKED_AFTER_MS = 1000;   /**< When the radio has something already. */
    static constexpr uint32_t FOR_EVER = 0;

    explicit RadioSleep(RadioSleepBoard &board) : board_(board) {}

    /**
     * @brief Returns when the device has to be awake: for a person, for what the radio has to show, or after `forMs`.
     * @return false: it could not sleep.
     */
    bool run(uint32_t forMs);

private:
    WokenBy sleepWithRadioOn(uint32_t leftMs);

    RadioSleepBoard &board_;
};
