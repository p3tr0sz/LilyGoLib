/**
 * @file  worst_first.cpp
 * @brief The order of apps by what they leave of internal RAM (worst_first.h).
 */
#include "worst_first.h"

#include <algorithm>
#include <cstring>

bool lost_more(const AppRamRow &a, const AppRamRow &b)
{
    return a.worst_free != b.worst_free ? a.worst_free < b.worst_free : a.worst_largest < b.worst_largest;
}

static bool comes_first(const AppRamRow &a, const AppRamRow &b)
{
    if ((a.counted == 0) != (b.counted == 0)) return b.counted == 0;
    if (lost_more(a, b)) return true;
    if (lost_more(b, a)) return false;
    return strcmp(a.app, b.app) < 0;
}

void sort_worst_first(std::vector<AppRamRow> &apps)
{
    std::sort(apps.begin(), apps.end(), comes_first);
}
