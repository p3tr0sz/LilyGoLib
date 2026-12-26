/**
 * @file  app_fixture.h
 * @brief Descriptions for tests that need an app but none in particular.
 */
#pragma once

#include "core/app/app_registry.h"

inline const AppRegistry NO_APPS;

inline AppInstance fixture_create(const AppContext &)
{
    return AppInstance();
}

inline bool fixture_never_available()
{
    return false;
}

inline AppDescription fixture_app(const char *id, const char *name = "Some App")
{
    static const char icon = 0;
    AppDescription app = {};
    app.id = id;
    app.name = name;
    app.summary = "Does something.";
    app.category = AppCategory::Tools;
    app.icon = &icon;
    app.create = fixture_create;
    return app;
}
