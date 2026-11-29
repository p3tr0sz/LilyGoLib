/**
 * @file  refusal_switch.h
 * @brief Makes the next acquire of a named resource fail, so tests can walk the refusal path
 *        (the simulator's POST /api/_dev/refuse). The simulator halves of the concrete resources
 *        ask it before they start; the watch never arms it.
 */
#pragma once

/* The next refusal_switch_take(name) returns true. Up to four names are armed at once. */
void refusal_switch_arm(const char *resource_name);

/* true once after an arm for that name, which it disarms. */
bool refusal_switch_take(const char *resource_name);

void refusal_switch_clear(void);
