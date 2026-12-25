/**
 * @file  soak_results.h
 * @brief What one soak run saw of its apps. The ledger counts since the watch started, so an app that once lost
 *        RAM keeps that as its worst change for good; a run must judge its own rounds only.
 *
 *   results.begin(apps);
 *   results.round_begins(ledger_row);  ...the app opens, closes and memory settles...  results.round_over(ledger_row);
 */
#pragma once

#include "ram_ledger.h"

#include <cstddef>
#include <vector>

class SoakResults {
public:
    /* Forgets the run before. Takes the memory for `apps` rows now: the rounds need none. */
    void begin(size_t apps);

    /* The app's row in the ledger just before it opens. */
    void round_begins(const AppRamRow &ledger) { before_ = ledger; }
    /* The same row once its change has been taken, or when that will not happen any more. */
    void round_over(const AppRamRow &ledger);
    /* The app of a round that is not over, "" for none. */
    const char *open_round() const { return before_.app; }

    /* As in the ledger, in the order the apps came first; without those that had no round yet. */
    const std::vector<AppRamRow> &rows() const { return rows_; }

private:
    AppRamRow &row(const char *app);

    std::vector<AppRamRow> rows_;
    AppRamRow before_ = {};
};
