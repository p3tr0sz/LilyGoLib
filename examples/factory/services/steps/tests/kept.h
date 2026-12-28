/**
 * @file  kept.h
 * @brief Kept days written down as a list, today first.
 */
#pragma once

#include "services/steps/kept_days.h"

#include <initializer_list>

inline KeptDays kept(std::initializer_list<DayOfSteps> days)
{
    KeptDays all;
    for (const DayOfSteps &day : days) all.append(day);
    return all;
}
