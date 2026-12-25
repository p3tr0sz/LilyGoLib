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

/* Closing, in this order:
 *  1. The shell frees the memory it held for closing (closing_reserve.h), because LVGL needs a little for
 *     steps 2 and 4. Another task may take it first; nothing can rule that out.
 *  2. The page lets go of focus, editing and touch. The app still hears of it (LV_EVENT_DEFOCUSED,
 *     LV_EVENT_INDEV_RESET), and a close it asks for now does nothing.
 *  3. The app is destroyed. Its widgets are still there, so a destructor may write to them.
 *  4. The page is deleted, with every widget on it.
 *  5. The declared buffers are freed (app_buffer.h), then the resources given back.
 * In step 4 LVGL calls whoever listens for LV_EVENT_DELETE, and LV_EVENT_ALL includes it, also when it is
 * written as 0, {} or LV_EVENT_PREPROCESS alone. A callback of the app would get a pointer to the destroyed
 * app, so an app registers for neither. The same goes for lv_obj_null_on_delete() and
 * lv_anim_set_deleted_cb(). check_architecture.py refuses all four. An app that binds widgets to an
 * lv_subject_t of its own calls lv_subject_deinit() in its destructor.
 *
 * A callback that LVGL calls must not throw, on any page: LVGL is C and cannot pass an exception on, so on
 * the watch it ends the firmware. The shell can only catch what build() and the interfaces below throw. */
class AppScreen {
public:
    /* Gives back everything the app took, from any state it can be in: tasks, timers, files, radios,
     * callbacks, memory. Nothing of the app runs after this. Must not throw: a destructor is
     * noexcept, so nobody can catch it and the firmware ends. */
    virtual ~AppScreen() = default;
    /* root: an empty page the shell owns and deletes, see AppFrame. Its user data is the shell's too. */
    virtual void build(lv_obj_t *root) = 0;
};

/* Back closes something inside the app first, for example a mode. true: handled, the app stays
 * open. false, or no handler: the app closes. It is asked on both kinds of page (AppFrame), for every
 * way back the board has; an app never looks for the swipe itself. Sub-pages pushed with the ui_kit
 * close by themselves and need no handler. */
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
