/**
 * @file  watch_parts.h
 * @brief The parts of the watch that one owner at a time uses, and the lists the apps declare
 *        (AppDescription::resources).
 *
 * Mic, Music Eyes and FM Radio only listen for show, so they do not end a recording of the web desktop: they
 * take the microphone if it is free. Recorder and Walkie Talkie record, so they ask the desktop to let go.
 *
 * Without a claim, on purpose: the short sounds of Presence, GNSS, LED Strip and the start of the watch.
 */
#pragma once

#include "one_owner_part.h"

extern OneOwnerPart microphone_part;     /* "Microphone" */
extern OneOwnerPart speaker_part;        /* "Speaker" */
extern OneOwnerPart lora_radio_part;     /* "LoRa radio": the SX1262, or the CC1101 of a pager */

extern const app_resource_t *const listening_app_resources[];    /* Mic, Music Eyes */
extern const app_resource_t *const recording_app_resources[];    /* Recorder, Walkie Talkie */
extern const app_resource_t *const fm_radio_app_resources[];     /* its own chip, the microphone and the speaker */
extern const app_resource_t *const speaker_app_resources[];      /* Player, I2S Test, NES */
extern const app_resource_t *const lora_app_resources[];         /* LoRa Hub, LoRaWAN, Sub-G */
