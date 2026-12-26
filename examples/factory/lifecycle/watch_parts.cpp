/**
 * @file  watch_parts.cpp
 * @brief The microphone, the speaker and the LoRa radio, each with one owner at a time (watch_parts.h).
 */
#include "watch_parts.h"

OneOwnerPart microphone_part("Microphone");
OneOwnerPart speaker_part("Speaker");
OneOwnerPart lora_radio_part("LoRa radio");

const app_resource_t *const listening_app_resources[] = { &microphone_part.for_apps_if_free, NULL };
const app_resource_t *const recording_app_resources[] = { &microphone_part.for_apps, &speaker_part.for_apps, NULL };
const app_resource_t *const fm_radio_app_resources[] = { &microphone_part.for_apps_if_free, &speaker_part.for_apps,
                                                         NULL };
const app_resource_t *const speaker_app_resources[] = { &speaker_part.for_apps, NULL };
const app_resource_t *const lora_app_resources[] = { &lora_radio_part.for_apps, NULL };
