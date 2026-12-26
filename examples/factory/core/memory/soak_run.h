/**
 * @file  soak_run.h
 * @brief Opens and closes apps over and over, so that the memory ledger can show which of them leak.
 *
 * Each round waits until memory is at rest, opens the app, holds it open, closes it. An app goes through all its
 * rounds before the next one starts: a leak then shows as the same change again and again. It runs by itself
 * from poll(), because apps that use Bluetooth take down the network a script would drive it over.
 */
#pragma once

#include "core/time/elapsed_time.h"
#include "soak_results.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

/* What a person at the watch would do and see, and what the memory ledger says about it. */
class SoakActions {
public:
    /* The screen is on and takes a tap; wakes it if not, so it is asked until it says yes. */
    virtual bool ready_for_tap() = 0;
    virtual void open(const std::string &app) = 0;
    virtual bool app_is_open() = 0;
    /* `attempt` counts from 0: a first try can land on something that keeps the gesture for itself. */
    virtual void close(unsigned attempt) = 0;
    /* The change of the app closed last has been taken. */
    virtual bool memory_at_rest() = 0;
    /* RamLedger::row_of() */
    virtual AppRamRow ledger_row(const char *app) = 0;
    /* How long after a close its change is taken. */
    virtual uint32_t settle_ms() = 0;
    virtual void set_settle_ms(uint32_t settle_ms) = 0;

protected:
    ~SoakActions() = default;
};

struct SoakPlan {
    std::vector<std::string> apps;
    uint32_t times;               /* rounds per app */
    uint32_t open_ms;             /* how long each stays open */
    std::optional<uint32_t> settle_ms = std::nullopt;     /* SoakActions::settle_ms() during the run; as it is, if left out */
};

enum class SoakState {
    kIdle,         /* never started */
    kClearing,     /* closing an app that somebody left open */
    kWaiting,      /* for memory to come to rest, and the screen to take a tap */
    kOpened,       /* the app has just opened, which may have taken seconds */
    kHolding,      /* the app is open, its time runs */
    kClosing,
    kDone,
    kStopped,
    kStuck,        /* an app did not close: the ones after it were not tried */
};

class SoakRun {
public:
    static constexpr uint32_t kCloseRetryMs = 1500;   /* a swipe and the page sliding out */
    static constexpr unsigned kCloseAttempts = 8;

    explicit SoakRun(SoakActions &actions) : actions_(actions) {}

    /* false, and nothing changes, while a run is going on. A plan without apps or rounds is done at once. */
    bool start(const SoakPlan &plan);
    /* Closes the app that is open, then ends. */
    void stop();
    /* When the run ends, memory settles as before it. */
    void poll(uint32_t now_ms);

    SoakState state() const { return state_; }
    bool running() const;
    /* The app it is at (the last one once done), "" without a plan; and its finished rounds. */
    const char *app() const;
    uint32_t rounds_done() const { return round_; }
    size_t apps_done() const { return app_; }
    /* With its settle_ms, also when it was left out. */
    const SoakPlan &plan() const { return plan_; }
    /* Rounds in which the app did not open: refused, or gone by the time it was looked at. */
    uint32_t not_opened() const { return not_opened_; }
    /* Of the rounds so far; when the run is done, of all of them. */
    const std::vector<AppRamRow> &results() const { return results_.rows(); }

private:
    void step(uint32_t now_ms);
    void open_when_ready(uint32_t now_ms);
    void close_when_due(uint32_t now_ms);
    void begin_closing(uint32_t now_ms);
    bool closed(uint32_t now_ms);
    void finish_round();
    void take_result();

    SoakActions &actions_;
    SoakPlan plan_ = {};
    SoakResults results_;
    SoakState state_ = SoakState::kIdle;
    size_t app_ = 0;
    uint32_t round_ = 0;
    uint32_t not_opened_ = 0;
    unsigned close_attempt_ = 0;
    uint32_t usual_settle_ms_ = 0;
    bool stopping_ = false;
    ElapsedTime held_;
    ElapsedTime since_close_;        /* the last close attempt */
};
