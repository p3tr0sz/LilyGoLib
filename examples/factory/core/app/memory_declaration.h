/**
 * @file  memory_declaration.h
 * @brief Finds mistakes in the memory an app declares: a test over the app list does it, before the watch would.
 */
#pragma once

#include "app_description.h"

/* The longest name of a buffer, so that the refusal which names it fits (open_app_memory.h). */
constexpr size_t LONGEST_BUFFER_NAME = 24;

/* What is wrong ("a buffer has no name"), or nullptr. An app with a mistake does not open. */
const char *memory_declaration_mistake(const AppDescription &app);
