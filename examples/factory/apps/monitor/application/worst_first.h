/**
 * @file  worst_first.h
 * @brief The order of apps by what they leave of internal RAM.
 */
#pragma once

#include "core/memory/ram_ledger.h"

#include <vector>

/* Its worst change in free is worse; if those are equal, the one in the largest block. */
bool lost_more(const AppRamRow &a, const AppRamRow &b);

/* For people: the app that lost most first, equal ones by name. Apps that were never counted come last, because their
 * 0 says nothing. Allocates nothing. */
void sort_worst_first(std::vector<AppRamRow> &apps);
