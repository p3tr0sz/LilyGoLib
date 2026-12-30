/**
 * @file  saved_app_order.h
 * @brief The orders the person gave the apps and their categories, kept in app_order.json and category_order.json next to
 *        settings.json.
 */
#pragma once

#include "core/app/app_order_store.h"

/* UI thread */
AppOrderStore &saved_app_order();
AppOrderStore &saved_category_order();          /* the names of the categories (core/app/category_order.h) */
