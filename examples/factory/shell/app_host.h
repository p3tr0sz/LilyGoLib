/**
 * @file  app_host.h
 * @brief Opens and closes the one app that is open, from its description.
 *
 * Closing always happens in this order: the app's instance is destroyed, then the page it was built
 * on, then its resources are given back, then the launcher shows. Everything runs on the UI thread.
 *
 * An app is never destroyed while its own code runs. Back comes from the page's back button or
 * from the end of its slide, and both belong to the shell, so then no callback of the app is on the
 * stack. A close asked for from inside a call into the app waits until that call has returned.
 */
#pragma once

#include "app_stage.h"

typedef struct _lv_event_t lv_event_t;

class AppHost {
public:
    explicit AppHost(AppStage &stage) : stage_(stage) {}
    AppHost(const AppHost &) = delete;
    AppHost &operator=(const AppHost &) = delete;

    /* false: nothing changed on screen (locked, another app is open, or its resources were refused).
     * true also when the app threw while opening and the launcher is back. */
    bool open(const AppDescription &app);

    /* Back to the launcher, whether or not an app is open. */
    void close();

    /* Passed on to the open app when it asked for them. */
    void theme_changed();
    void screen_off();
    void screen_on();

private:
    template <typename Call> bool call_app(Call call);
    template <typename Call> void tell_app(Call call);
    static void page_back_cb(lv_event_t *event);
    void build(lv_obj_t *area);
    void back();
    void destroy_app();
    void leave();
    void fail();

    AppStage &stage_;
    const AppDescription *app_ = nullptr;
    AppInstance instance_;
    lv_obj_t *page_ = nullptr;
    bool in_app_ = false;               /* a call into the app is on the stack */
    bool close_when_returned_ = false;
};
