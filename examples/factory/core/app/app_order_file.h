/**
 * @file  app_order_file.h
 * @brief The text of app_order.json: {"order":["ble-scan","wifi"]}. Firmware before the ids wrote
 *        numbers there, hashes of names; they are turned into ids while reading.
 */
#pragma once

#include <string>
#include <vector>

struct AppOrderText {
    bool is_whole = false;              /* false: damaged or cut off, and the rest is empty */
    bool has_old_entries = false;       /* some were hashes of names */
    std::vector<std::string> ids;
};

AppOrderText app_order_parse(const std::string &text);
std::string app_order_format(const std::vector<std::string> &ids);
