/**
 * @file  power.h
 * @brief The battery as the watch reads it, what goes on that needs the watch to stay on, and the ways to end it.
 */
#pragma once

#include "core/time/elapsed_time.h"

#include <cstdint>
#include <optional>

struct BatteryReading {
    uint16_t millivolts;        /* 0: not known, because there is no battery or the power chip does not answer */
    bool has_usb;
};

/* A few reads on the I2C bus: UI thread, and not more often than every few seconds. */
BatteryReading read_battery();

/* What would be cut off if the power went now. */
enum class RunningWork : uint8_t { Update, Transfer, Recording };
constexpr RunningWork ALL_WORK[] = { RunningWork::Update, RunningWork::Transfer, RunningWork::Recording };

/* Which of them go on at the same time. */
class WorkSet {
public:
    WorkSet() = default;
    static WorkSet all()
    {
        WorkSet all;
        for (const RunningWork work : ALL_WORK) all.add(work);
        return all;
    }
    void add(RunningWork work) { bits_ |= bit_of(work); }
    void add(WorkSet other) { bits_ |= other.bits_; }
    bool has(RunningWork work) const { return bits_ & bit_of(work); }
    bool has_all_of(WorkSet other) const { return (other.bits_ & ~bits_) == 0; }
    bool is_empty() const { return bits_ == 0; }
    bool operator==(WorkSet other) const { return bits_ == other.bits_; }

private:
    static uint8_t bit_of(RunningWork work) { return static_cast<uint8_t>(1U << static_cast<uint8_t>(work)); }

    uint8_t bits_ = 0;
};

/* For as long as one of these exists, a person who switches the watch off, restarts it or lets it sleep is warned first. The
 * low battery does not wait for it, so it may go on for hours. Any task. */
class WorkInProgress {
public:
    explicit WorkInProgress(RunningWork work);
    ~WorkInProgress();
    WorkInProgress(const WorkInProgress &) = delete;
    WorkInProgress &operator=(const WorkInProgress &) = delete;

private:
    const RunningWork work_;
};

/* What goes on right now, of these and of PowerStaysOn. Takes no lock. */
WorkSet running_work();

/* The same warning, and the watch does not switch itself off either: something is written that would be worth nothing half
 * done. Only for what ends by itself within minutes, as the battery goes on emptying. On the stack of whoever writes; any
 * task. */
class PowerStaysOn {
public:
    explicit PowerStaysOn(RunningWork work);
    ~PowerStaysOn();
    PowerStaysOn(const PowerStaysOn &) = delete;
    PowerStaysOn &operator=(const PowerStaysOn &) = delete;

private:
    const WorkInProgress warns_;
};

/* A PowerStaysOn for a file that comes in piece by piece from somebody who may go away without a word.
 * One task. Whoever has it calls look() a few times a second, and done() when nobody will any more. */
class PowerWhileGrowing {
public:
    void look(uint32_t size, uint32_t now_ms);
    void done() { stays_on_.reset(); size_.reset(); }

private:
    static constexpr uint32_t GIVEN_UP_AFTER_MS = 10 * 1000;      /* without a new piece */

    std::optional<PowerStaysOn> stays_on_;
    std::optional<uint32_t> size_;
    ElapsedTime since_piece_;
};

/* Nobody has a PowerStaysOn. */
bool power_may_go_off();

/* What "Power off" does on this board. */
enum class PowerOffKind : uint8_t {
    Shutdown,       /* the power chip cuts the power */
    ShipMode,       /* it cuts off the battery, which it does only without USB */
    DeepSleep,      /* there is no such chip: the watch sleeps until BOOT is pressed */
};

/* The ways to end the watch, without a word to the person: for that there is a WatchLeaver. UI thread. */
class PowerSwitch {
public:
    virtual PowerOffKind kind() const = 0;
    virtual const char *chip_name() const = 0;
    virtual bool can_shut_down() const = 0;     /* false: ship mode, and power comes in through USB */

    /* On a board it comes back only when the power has not gone, with false. In the simulator true when it would have. */
    virtual bool shut_down() = 0;
    virtual void sleep() = 0;                   /* deeply; comes back only when the board could not */
    virtual void restart() = 0;                 /* comes back only in the simulator */

protected:
    ~PowerSwitch() = default;
};

PowerSwitch &power_switch();

enum class Leaving : uint8_t { PowerOff, Restart, Sleep };

/* What a person uses to end the watch: it warns when something runs, shows what comes and saves what has to be saved. The app
 * that asks stays as it is, and nothing of its page is touched, so a callback of a widget may ask. UI thread. */
class WatchLeaver {
public:
    virtual void leave(Leaving how) = 0;

protected:
    ~WatchLeaver() = default;
};

WatchLeaver &watch_leaver();

#ifndef ARDUINO
/* How often the simulator would have slept deeply or restarted since its start. */
struct SimPowerEnds {
    uint32_t sleeps = 0, restarts = 0;
};
SimPowerEnds sim_power_ends();
#endif
