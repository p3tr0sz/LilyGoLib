/**
 * @file  soak_results.cpp
 * @brief What one soak run saw of its apps (soak_results.h).
 */
#include "soak_results.h"

#include <algorithm>
#include <cstring>

void SoakResults::begin(size_t apps)
{
    rows_.clear();
    rows_.reserve(apps);
    before_ = {};
}

AppRamRow &SoakResults::row(const char *app)
{
    const auto found = std::find_if(rows_.begin(), rows_.end(),
                                    [&](const AppRamRow &r) { return strcmp(r.app, app) == 0; });
    if (found != rows_.end()) return *found;
    AppRamRow fresh = {};
    memcpy(fresh.app, app, sizeof(fresh.app));
    rows_.push_back(fresh);
    return rows_.back();
}

void SoakResults::round_over(const AppRamRow &ledger)
{
    AppRamRow &result = row(ledger.app);
    result.opens += ledger.opens - before_.opens;
    result.refusals += ledger.refusals - before_.refusals;
    result.failures += ledger.failures - before_.failures;
    if (ledger.counted != before_.counted) add_change(result, ledger.last_free, ledger.last_largest);
    before_ = {};
}
