/**
 * @file  hal_interface.h
 * @brief What audio_worker_esp.cpp and audio_pause_esp.cpp take from the real one, for audio_player_host_test.cpp.
 */
#pragma once

#include "fake_freertos.h"

enum app_event { APP_EVENT_PLAY, APP_EVENT_RECOVER };

struct audio_params_t {
    app_event event;
};

void hw_set_play_stop();
