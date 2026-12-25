#include "app_catalog.h"

#include "core/app/app_past_names.h"

#include <stdio.h>

static AppRegistry s_apps;

static bool is_error(AppRegistry::AddResult result)
{
    return result != AppRegistry::AddResult::Added && result != AppRegistry::AddResult::NotAvailable;
}

void app_catalog_fill(const AppDescription *const *apps, size_t count, void (*log_error)(const char *line))
{
    for (size_t i = 0; i < count; i++) {
        const AppRegistry::AddResult result = s_apps.add(*apps[i]);
        if (!is_error(result)) continue;
        const char *id = apps[i]->id;
        char line[96];
        snprintf(line, sizeof(line), "app '%s' is missing: %s", id ? id : "?", app_add_result_text(result));
        log_error(line);
    }
}

const AppRegistry &app_catalog()
{
    return s_apps;
}

const AppDescription *app_catalog_find(const char *id_or_name)
{
    if (const AppDescription *app = s_apps.find(id_or_name)) return app;
    if (const AppDescription *app = s_apps.find_by_name(id_or_name)) return app;
    return s_apps.find(app_id_of_past_name(id_or_name));
}

const char *app_catalog_name(const char *id_or_name)
{
    const AppDescription *app = app_catalog_find(id_or_name);
    return app ? app->name : "";
}
