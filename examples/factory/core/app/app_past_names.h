/**
 * @file  app_past_names.h
 * @brief The names apps had before they had ids. Settings saved by that firmware hold a hash of the
 *        name, so this list never loses a line; an app added since needs none.
 */
#pragma once

#include <stdint.h>

/* FNV-1a: what older firmware saved of a name, and what the face corners save of an id. */
uint32_t app_text_hash(const char *text);

/* The id of the app that had this name; nullptr when there was none. */
const char *app_id_of_past_name(const char *name);
const char *app_id_of_past_name_hash(uint32_t hash);
