/**
 * @file  create_screen.h
 * @brief The page of the app, for sd_card_app.cpp, which needs nothing else of ui/.
 */
#pragma once

#include "apps/sd-card/application/card_work.h"
#include "core/app/app_instance.h"

namespace sd_card {

/* All of it outlives the instance. memory: with TEST_BLOCK. */
AppInstance create_screen(CardStorage &storage, Clock clock, const AppMemory &memory);

}   // namespace sd_card
