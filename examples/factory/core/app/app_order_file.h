/**
 * @file  app_order_file.h
 * @brief The text of app_order.json: {"order":["ble-scan","wifi"]}. Firmware before the ids wrote
 *        numbers there, hashes of names; they are turned into ids while reading.
 *
 * Going back to that firmware: it reads each id as the number 0, so it shows its default order and leaves
 * the file alone. The order is there again after the next update, unless the person rearranges the
 * apps in the meantime: then that firmware writes its hashes over it. A face corner set to an app by
 * firmware with ids stays empty there (app_of_saved_hash() in app_order.h).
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
