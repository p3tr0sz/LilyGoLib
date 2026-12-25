#include "app_registry.h"

#include <string.h>

static constexpr size_t MAX_ID_LENGTH = 32;

static bool is_valid_id(const char *id)
{
    if (!id) return false;
    const size_t length = strspn(id, "abcdefghijklmnopqrstuvwxyz0123456789-");
    return length > 0 && length <= MAX_ID_LENGTH && id[length] == '\0';
}

static bool is_complete(const AppDescription &app)
{
    return is_valid_id(app.id) && app.name && app.name[0] && app.summary && app.summary[0] &&
           app.icon && app.create;
}

AppRegistry::AddResult AppRegistry::add(const AppDescription &app)
{
    if (!is_complete(app)) return AddResult::Incomplete;
    if (app.is_available && !app.is_available()) return AddResult::NotAvailable;
    if (find(app.id)) return AddResult::DuplicateId;
    if (count_ == CAPACITY) return AddResult::Full;
    apps_[count_++] = &app;
    return AddResult::Added;
}

const AppDescription *AppRegistry::at(size_t index) const
{
    return index < count_ ? apps_[index] : nullptr;
}

const AppDescription *AppRegistry::find(const char *id) const
{
    for (size_t i = 0; id && i < count_; i++) {
        if (strcmp(apps_[i]->id, id) == 0) return apps_[i];
    }
    return nullptr;
}

const AppDescription *AppRegistry::find_by_name(const char *name) const
{
    for (size_t i = 0; name && i < count_; i++) {
        if (strcmp(apps_[i]->name, name) == 0) return apps_[i];
    }
    return nullptr;
}

const char *app_add_result_text(AppRegistry::AddResult result)
{
    switch (result) {
    case AppRegistry::AddResult::Added:        return "added";
    case AppRegistry::AddResult::NotAvailable: return "not available on this watch";
    case AppRegistry::AddResult::Incomplete:   return "its description is incomplete";
    case AppRegistry::AddResult::DuplicateId:  return "another app has the same id";
    case AppRegistry::AddResult::Full:         return "the app list is full";
    }
    return "";
}
