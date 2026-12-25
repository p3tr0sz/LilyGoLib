/**
 * @file  app_arranging.h
 * @brief What is saved when the person puts the apps of one category in a new order.
 */
#pragma once

#include "app_description.h"
#include "app_order_store.h"

#include <string>
#include <vector>

/* `rows`: the apps of one category that this watch has now, in their new order. `known`: every app of
 * the firmware, also those it does not have now.
 *
 * The category keeps its places in the whole list, and no other app moves. An app of the category that
 * is absent now (its hardware is unplugged or did not answer, the USB port is in the other mode) stays
 * behind the app it was behind, so it is in its place when it returns. An id that no app has stays as
 * well: it may be an app of other firmware, and the list skips it. */
std::vector<std::string> app_order_after_arranging(const std::vector<std::string> &saved,
                                                   const AppDescription *const *known, size_t known_count,
                                                   const std::vector<const AppDescription *> &rows);

/* The same rows, saved. false: the person has to be told that they were not. Nothing is thrown, because LVGL
 * calls this and an exception in LVGL ends the firmware. order.ids() is what counts after that: the old order
 * when memory ran out, and the new one, until the next start, when only the file could not be written. */
bool save_arranged_apps(AppOrderStore &order, const AppDescription *const *known, size_t known_count,
                        const AppDescription *const *rows, size_t row_count) noexcept;
