#include "old_app_adapter.h"

namespace {

class OldAppScreen final : public AppScreen {
public:
    explicit OldAppScreen(const app_t &app) : app_(app) {}

    void build(lv_obj_t *root) override
    {
        if (!app_.setup_func_cb) return;
        try {
            app_.setup_func_cb(root);
        } catch (...) {
            /* Its back handler will not run, so this is the only chance to give back hardware and
             * timers. The half-built page is still there: exit handlers check their widgets. */
            if (app_.exit_func_cb) app_.exit_func_cb(root);
            throw;
        }
    }

private:
    const app_t &app_;
};

}   // namespace

AppInstance open_old_app(const app_t &app)
{
    AppInstance instance;
    instance.screen = std::make_unique<OldAppScreen>(app);
    return instance;
}
