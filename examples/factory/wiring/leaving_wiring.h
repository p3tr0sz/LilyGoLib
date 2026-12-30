/**
 * @file  leaving_wiring.h
 * @brief Connects what ends the watch (shell/leaving_watch.h) to its power chip, its steps and its messages. The Power app and
 *        the power menu have watch_leaver() of services/power/ instead.
 */
#pragma once

#include "shell/leaving_watch.h"

LeavingWatch &leaving_watch();

/* What the steps and the mesh have not written yet. For whoever restarts the watch in another way. UI thread only. */
void save_before_leaving();
