/**
 * @file  soak_run.cpp
 * @brief Opens and closes apps over and over (soak_run.h).
 */
#include "soak_run.h"

#include <algorithm>

bool SoakRun::start(const SoakPlan &plan)
{
    if (running()) return false;
    stopping_ = false;
    plan_ = plan;
    usual_settle_ms_ = actions_.settle_ms();
    if (!plan_.settle_ms) plan_.settle_ms = usual_settle_ms_;
    results_.begin(plan.apps.size());
    app_ = 0;
    round_ = 0;
    not_opened_ = 0;
    state_ = plan_.apps.empty() || plan_.times == 0 ? SoakState::kDone : SoakState::kWaiting;
    if (running()) actions_.set_settle_ms(*plan_.settle_ms);
    return true;
}

void SoakRun::stop()
{
    stopping_ = running();
}

bool SoakRun::running() const
{
    return state_ != SoakState::kIdle && state_ != SoakState::kDone && state_ != SoakState::kStopped &&
           state_ != SoakState::kStuck;
}

const char *SoakRun::app() const
{
    if (plan_.apps.empty()) return "";
    return plan_.apps[std::min(app_, plan_.apps.size() - 1)].c_str();
}

void SoakRun::poll(uint32_t now_ms)
{
    if (!running()) return;
    step(now_ms);
    if (!running()) actions_.set_settle_ms(usual_settle_ms_);
}

void SoakRun::step(uint32_t now_ms)
{
    switch (state_) {
    case SoakState::kWaiting: open_when_ready(now_ms); break;
    case SoakState::kOpened:
        held_.start(now_ms);
        state_ = SoakState::kHolding;
        break;
    case SoakState::kHolding: close_when_due(now_ms); break;
    case SoakState::kClearing:
        if (closed(now_ms)) state_ = SoakState::kWaiting;
        break;
    case SoakState::kClosing:
        if (closed(now_ms)) finish_round();
        break;
    case SoakState::kIdle:
    case SoakState::kDone:
    case SoakState::kStopped:
    case SoakState::kStuck: break;
    }
}

void SoakRun::open_when_ready(uint32_t now_ms)
{
    if (actions_.app_is_open()) {
        begin_closing(now_ms);
        state_ = SoakState::kClearing;
        return;
    }
    if (stopping_) {
        take_result();
        state_ = SoakState::kStopped;
        return;
    }
    if (!actions_.memory_at_rest()) return;
    take_result();
    if (app_ == plan_.apps.size()) {
        state_ = SoakState::kDone;       /* only now: the last close has been counted */
        return;
    }
    if (!actions_.ready_for_tap()) return;
    results_.round_begins(actions_.ledger_row(plan_.apps[app_].c_str()));
    actions_.open(plan_.apps[app_]);
    if (actions_.app_is_open()) {
        state_ = SoakState::kOpened;
        return;
    }
    not_opened_++;
    finish_round();
}

void SoakRun::close_when_due(uint32_t now_ms)
{
    if (!stopping_ && held_.elapsed(now_ms) < plan_.open_ms) return;
    begin_closing(now_ms);
    state_ = SoakState::kClosing;
}

void SoakRun::begin_closing(uint32_t now_ms)
{
    close_attempt_ = 0;
    since_close_.start(now_ms);
    actions_.close(close_attempt_);
}

/* Tries again now and then, and gives up after kCloseAttempts. */
bool SoakRun::closed(uint32_t now_ms)
{
    if (!actions_.app_is_open()) return true;
    if (since_close_.elapsed(now_ms) < kCloseRetryMs) return false;
    if (++close_attempt_ >= kCloseAttempts) {
        take_result();
        state_ = SoakState::kStuck;
        return false;
    }
    since_close_.start(now_ms);
    actions_.close(close_attempt_);
    return false;
}

/* Of the round before, if there was one. */
void SoakRun::take_result()
{
    const char *const app = results_.open_round();
    if (app[0]) results_.round_over(actions_.ledger_row(app));
}

void SoakRun::finish_round()
{
    state_ = SoakState::kWaiting;
    if (++round_ < plan_.times) return;
    round_ = 0;
    app_++;
}
