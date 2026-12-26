/**
 * @file  app_host.h
 * @brief Opens and closes the one app that is open, from its description.
 *
 * Closing follows "Closing an app: specification" in docs/next-step-sd-apps-and-memory.md: focus and
 * touch are taken off the page, the instance is destroyed, then the page it was built on, then its
 * buffers are freed and its resources given back, then the launcher shows, each once per opening. With no
 * app open, closing does nothing. Calls from another thread than the UI's are refused and logged.
 *
 * An app is never destroyed while its own code runs. Back comes from the page's back button or
 * from the end of its slide, and both belong to the shell. close() may come from a button or timer
 * of the app, which LVGL calls without AppHost knowing, so it closes only once that has returned.
 */
#pragma once

#include "app_stage.h"
#include "closing_time.h"
#include "core/app/app_closer.h"
#include "core/app/open_app_memory.h"

typedef struct _lv_event_t lv_event_t;

class AppHost final : public AppCloser {
public:
    /* `installed`: what an app gets to see of the others. */
    AppHost(AppStage &stage, AppHeap &heap, const AppRegistry &installed, Clock clock = milliseconds_since_start)
        : stage_(stage), memory_(heap), installed_(installed), clock_(clock) {}
    AppHost(const AppHost &) = delete;
    AppHost &operator=(const AppHost &) = delete;

    /* false: nothing changed on screen (locked, another app is open, or its resources or memory were
     * refused). true also when the app threw while opening and the launcher is back. */
    bool open(const AppDescription &app);

    /* Closes the open app soon; the app itself asks through this, as its AppCloser. */
    void close() override;

    /* Closes the open app at once. Only for old apps (menu_show()): their callback goes on
     * running, which is safe because their code is not in the instance. */
    void close_old_app();

    /* nullptr when no app is open. Set from before create() until the app is destroyed. */
    const AppDescription *current_app() const { return app_; }

    /* Passed on to the open app when it asked for them. */
    void theme_changed();
    void screen_off();
    void screen_on();

private:
    template <typename Call> bool call_app(Call call);
    template <typename Call> void tell_app(Call call);
    static void page_back_cb(lv_event_t *event);
    static void close_job(void *host);
    bool is_wrong_thread(const char *call);
    bool take_memory(const AppDescription &app);
    lv_obj_t *make_page(lv_obj_t *area);
    void build(lv_obj_t *area);
    void log_unheard_buttons();
    void back();
    ClosingTime destroy_app();
    void leave();
    void fail();
    void return_to_launcher(const ClosingTime &closing);

    AppStage &stage_;
    OpenAppMemory memory_;              /* above the app, which may use its buffers in its destructor */
    const AppRegistry &installed_;
    const Clock clock_;
    const AppDescription *app_ = nullptr;
    AppInstance instance_;
    lv_obj_t *page_ = nullptr;          /* made and deleted here; an old app has none */
    bool in_app_ = false;               /* a call into the app is on the stack */
    bool close_when_returned_ = false;
    bool is_close_asked_ = false;       /* close_job is on its way */
};
