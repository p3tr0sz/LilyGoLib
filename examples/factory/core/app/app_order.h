/**
 * @file  app_order.h
 * @brief The order the person gave the app list, saved as ids, and the one app a face corner holds.
 *
 * Firmware before the ids saved hashes of names. Both are read here, so a list arranged then keeps
 * its order; what is saved from now on survives a rename.
 */
#pragma once

#include "app_registry.h"

#include <string>
#include <vector>

/* Hashes of names to ids; a hash nobody had is dropped. */
std::vector<std::string> app_order_from_hashes(const uint32_t *hashes, size_t count);

/* The apps of the registry, first those in `order` (an unknown or repeated id is skipped), then the
 * rest as registered: a new app joins at the end. Returns how many it wrote to out. */
size_t apps_in_order(const AppRegistry &apps, const std::vector<std::string> &order,
                     const AppDescription **out, size_t max);

/* A face corner saves app_text_hash() of the id, and older firmware that of the name. Firmware from
 * before the ids does not know the first and shows nothing in such a corner.
 * nullptr when this watch has no such app. */
const AppDescription *app_of_saved_hash(const AppRegistry &apps, uint32_t hash);
