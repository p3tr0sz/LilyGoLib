/**
 * @file  app_registry.h
 * @brief The apps this watch has, in the order the app list shows them by default.
 *
 * Filled once at start-up from apps/app_list.cpp. Holds pointers to constant descriptions.
 */
#pragma once

#include "app_description.h"

#include <stddef.h>

class AppRegistry {
public:
    static constexpr size_t CAPACITY = 80;

    enum class AddResult {
        Added,
        NotAvailable,       /* its hardware is missing, or it is left out of this build: normal */
        Incomplete,         /* no id, name, icon or create(), or an id that is not [a-z0-9-] */
        DuplicateId,
        Full,
    };

    AddResult add(const AppDescription &app);

    size_t count() const { return count_; }
    const AppDescription *at(size_t index) const;           /* nullptr past the end */
    const AppDescription *find(const char *id) const;       /* nullptr when there is none */
    const AppDescription *find_by_name(const char *name) const;

private:
    const AppDescription *apps_[CAPACITY] = {};
    size_t count_ = 0;
};

const char *app_add_result_text(AppRegistry::AddResult result);     /* for the log */
