/**
 * @file  old_app.h
 * @brief What the descriptions in this folder are written with. Each app that moves to apps/<id>/
 *        takes its description along; the folder is gone when the last one has.
 */
#pragma once

#include "shell/old_app_adapter.h"

#include <lvgl.h>

/* The part of a description that a build switch decides. An app left out keeps its description, so
 * the list stays the same everywhere, but nothing of the app ends up in the binary. */
struct OldAppCode {
    AppInstance (*create)(const AppContext &context);
    bool (*is_available)();
    const app_resource_t *const *resources;
};

constexpr bool never_available()
{
    return false;
}

static constexpr OldAppCode LEFT_OUT = { nullptr, never_available, nullptr };

template <app_t &App>
constexpr OldAppCode built_in(bool (*is_available)() = nullptr, const app_resource_t *const *resources = nullptr)
{
    return { create_old_app<App>, is_available, resources };
}

constexpr AppDescription old_app(const char *id, const char *name, const char *summary, AppCategory category,
                                 const lv_image_dsc_t *icon, const OldAppCode &code)
{
    AppDescription app = {};
    app.id = id;
    app.name = name;
    app.summary = summary;
    app.category = category;
    app.icon = code.create ? icon : nullptr;    /* the picture of an app left out stays out too */
    app.create = code.create;
    app.frame = AppFrame::WholeScreen;
    app.is_available = code.is_available;
    app.resources = code.resources;
    return app;
}
