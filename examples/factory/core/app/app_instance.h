/**
 * @file  app_instance.h
 * @brief What an open app is to the shell: one screen, and the small abilities it chose to have.
 *
 * An app implements only what it uses. A new ability is a new interface here, never a new method
 * on an existing one. The build has no run-time type information, so the shell cannot ask an
 * object what it supports: the app says so by filling in the pointers of AppInstance.
 *
 * Everything runs on the UI thread. The instance exists only while the app is open. The shell
 * destroys it exactly once per opening, never while the app's own code runs. Closing again does
 * nothing. An app's own stop functions are idempotent in the same way.
 */
#pragma once

#include <memory>
#include <stdint.h>

/* LVGL's object type, declared by name only: core does not know LVGL. */
typedef struct _lv_obj_t lv_obj_t;

class AppScreen {
public:
    /* Closing. Gives back everything the app took, from any state it can be in: tasks, timers, files,
     * radios, callbacks, memory. Nothing of the app runs after this. Must not throw: a destructor
     * is noexcept, so nobody can catch it and the firmware ends. */
    virtual ~AppScreen() = default;
    virtual void build(lv_obj_t *root) = 0;     /* root: an empty page the shell owns and deletes */
};

/* Back closes something inside the app first, for example a mode. true: handled, the app stays
 * open. Sub-pages pushed with the ui_kit close by themselves and need no handler. */
class BackHandler {
public:
    virtual bool handle_back() = 0;

protected:
    ~BackHandler() = default;
};

enum class AppButton : uint8_t { Power, Crown };

/* NOT CALLED YET: the shell has no place from which it could pass buttons on. An app that sets
 * AppInstance::buttons opens as usual, never hears of a button, and is named in the log. */
class ButtonHandler {
public:
    virtual bool handle_button(AppButton button) = 0;   /* true: handled, the shell does nothing */

protected:
    ~ButtonHandler() = default;
};

/* Only for what an app draws itself: shared cards and styles follow the theme on their own. */
class ThemeListener {
public:
    virtual void theme_changed() = 0;

protected:
    ~ThemeListener() = default;
};

class PowerListener {
public:
    virtual void screen_off() = 0;
    virtual void screen_on() = 0;

protected:
    ~PowerListener() = default;
};

struct AppInstance {
    std::unique_ptr<AppScreen> screen;          /* owns the app; the pointers below point into it */
    BackHandler *back = nullptr;
    ButtonHandler *buttons = nullptr;           /* not called yet, see ButtonHandler */
    ThemeListener *theme = nullptr;
    PowerListener *power = nullptr;
};
