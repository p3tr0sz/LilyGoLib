/**
 * @file  app_code.h
 * @brief The part of a description that a build switch decides. An app that is left out keeps its description, so the
 *        list of apps is the same in every build, but neither its code nor its picture gets into the program.
 *
 *   #if defined(EXCLUDE_QRCODE)
 *   static constexpr AppCode CODE = LEFT_OUT;
 *   #else
 *   static AppInstance create(const AppContext &context) { ... }
 *   LV_IMG_DECLARE(img_qrcode);
 *   static constexpr AppCode CODE = in_this_build(create, &img_qrcode);
 *   #endif
 *
 * The description then has CODE.icon, CODE.create and CODE.is_available.
 */
#pragma once

#include "app_description.h"

struct AppCode {
    AppInstance (*create)(const AppContext &context);
    const void *icon;                       /* an LVGL image source */
    bool (*is_available)();                 /* as in AppDescription */
};

/* `is_available`: does this watch have the hardware? Without one the app is always there. */
constexpr AppCode in_this_build(AppInstance (*create)(const AppContext &context), const void *icon,
                                bool (*is_available)() = nullptr)
{
    return { create, icon, is_available };
}

inline constexpr AppCode LEFT_OUT = { nullptr, nullptr, [] { return false; } };
