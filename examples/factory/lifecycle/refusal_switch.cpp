/**
 * @file  refusal_switch.cpp
 * @brief The next acquire of a named resource fails (refusal_switch.h).
 */
#include "refusal_switch.h"

#include <stdio.h>
#include <string.h>

#define REFUSAL_SLOTS 4

static char s_armed[REFUSAL_SLOTS][24];

void refusal_switch_arm(const char *resource_name)
{
    if (!resource_name || !resource_name[0]) return;
    for (auto &slot : s_armed) {
        if (strcmp(slot, resource_name) == 0) return;           /* already armed */
    }
    for (auto &slot : s_armed) {
        if (!slot[0]) {
            snprintf(slot, sizeof(slot), "%s", resource_name);
            return;
        }
    }
}

bool refusal_switch_take(const char *resource_name)
{
    if (!resource_name || !resource_name[0]) return false;
    for (auto &slot : s_armed) {
        if (strcmp(slot, resource_name) == 0) {
            slot[0] = '\0';
            return true;
        }
    }
    return false;
}

void refusal_switch_clear(void)
{
    for (auto &slot : s_armed) slot[0] = '\0';
}
