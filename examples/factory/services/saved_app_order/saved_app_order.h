/**
 * @file  saved_app_order.h
 * @brief The order the person gave the app list, kept in app_order.json next to settings.json.
 */
#pragma once

#include "core/app/app_order_store.h"

AppOrderStore &saved_app_order();       /* UI thread */
