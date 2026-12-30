/**
 * @file  leaving_wiring.h
 * @brief Connects what ends the watch (shell/leaving_watch.h) to its power chip, its steps and its messages. The Power app and
 *        the power menu have watch_leaver() of services/power/ instead.
 */
#pragma once

#include "shell/leaving_watch.h"

LeavingWatch &leaving_watch();
