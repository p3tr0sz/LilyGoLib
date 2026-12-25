#include "app_order.h"

#include "app_past_names.h"

std::vector<std::string> app_order_from_hashes(const uint32_t *hashes, size_t count)
{
    std::vector<std::string> ids;
    for (size_t i = 0; i < count; i++) {
        const char *id = app_id_of_past_name_hash(hashes[i]);
        if (id) ids.push_back(id);
    }
    return ids;
}

static bool contains(const AppDescription *const *apps, size_t count, const AppDescription *app)
{
    for (size_t i = 0; i < count; i++) {
        if (apps[i] == app) return true;
    }
    return false;
}

size_t apps_in_order(const AppRegistry &apps, const std::vector<std::string> &order,
                     const AppDescription **out, size_t max)
{
    size_t written = 0;
    const auto place = [&](const AppDescription *app) {
        if (app && written < max && !contains(out, written, app)) out[written++] = app;
    };
    for (const std::string &id : order) place(apps.find(id.c_str()));
    for (size_t i = 0; i < apps.count(); i++) place(apps.at(i));
    return written;
}

const AppDescription *app_of_saved_hash(const AppRegistry &apps, uint32_t hash)
{
    for (size_t i = 0; i < apps.count(); i++) {
        if (app_text_hash(apps.at(i)->id) == hash) return apps.at(i);
    }
    return apps.find(app_id_of_past_name_hash(hash));
}
