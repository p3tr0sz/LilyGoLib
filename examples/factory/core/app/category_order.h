/**
 * @file  category_order.h
 * @brief The order the person gave the categories of the app list, saved as their names.
 */
#pragma once

#include "app_category.h"
#include "app_order_store.h"

#include <string>
#include <vector>

/* The names of all the categories: first those in `saved` (an unknown or repeated one is skipped), then the rest in the order
 * of the firmware. */
std::vector<const char *> categories_in_order(const std::vector<std::string> &saved);

/* `rows`: the categories that have apps now, in their new order. One without apps now stays behind the one it was behind. */
std::vector<std::string> category_order_after_arranging(const std::vector<std::string> &saved, const std::vector<std::string> &rows);

/* The same, saved; as save_arranged_apps(). */
bool save_arranged_categories(AppOrderStore &order, const char *const *rows, size_t row_count) noexcept;
