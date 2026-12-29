/**
 * @file  scripted_app.h
 * @brief An app with every ability that does what the test tells it, and a watch to open it on.
 */
#pragma once

#include "core/app/tests/app_fixture.h"
#include "core/app/tests/fake_heap.h"
#include "fake_stage.h"
#include "shell/app_host.h"
#include "tools/host_test.h"

#include <functional>
#include <new>
#include <utility>

/* What the next app does; tests set it before opening, and every Watch starts with a fresh one. */
struct Script {
    std::function<void()> on_build = [] {};
    std::function<bool()> on_back = [] { return false; };
    std::function<void()> on_news = [] {};
    std::function<bool()> on_button = [] { return true; };
    std::function<void()> on_destroy = [] {};
};
inline Script s_script;
/* What the open app got in its context. */
inline AppCloser *s_closer = nullptr;
inline const AppMemory *s_memory = nullptr;

class ScriptedApp final : public AppScreen, public BackHandler, public ThemeListener, public PowerListener,
                          public ButtonHandler {
public:
    ~ScriptedApp() override
    {
        trace().push_back("destroyed");
        s_script.on_destroy();
    }
    void build(lv_obj_t *) override
    {
        trace().push_back("build");
        s_script.on_build();
    }
    bool handle_back() override
    {
        trace().push_back("back");
        return s_script.on_back();
    }
    void theme_changed() override { news("theme"); }
    void screen_off() override { news("screen off"); }
    void screen_on() override { news("screen on"); }
    bool handle_button(AppButton button, ButtonPress press) override
    {
        static const char *const PRESSES[] = { " click", " double", " long" };
        trace().push_back((button == AppButton::Boot ? "Boot" : "Power") + std::string(PRESSES[static_cast<int>(press)]));
        return s_script.on_button();
    }

private:
    static void news(const char *what)
    {
        trace().push_back(what);
        s_script.on_news();
    }
};

inline AppInstance create_with_every_ability(const AppContext &context)
{
    s_closer = &context.closer;
    s_memory = &context.memory;
    auto app = std::make_unique<ScriptedApp>();
    AppInstance instance;
    instance.back = app.get();
    instance.theme = app.get();
    instance.power = app.get();
    instance.buttons = app.get();
    instance.screen = std::move(app);
    return instance;
}

inline AppInstance create_without_abilities(const AppContext &)
{
    AppInstance instance;
    instance.screen = std::make_unique<ScriptedApp>();
    return instance;
}

inline AppInstance create_that_throws(const AppContext &)
{
    throw std::bad_alloc();
}

inline AppDescription app_with(AppInstance (*create)(const AppContext &), const char *id = "sample")
{
    AppDescription app = fixture_app(id, "Sample");
    app.create = create;
    return app;
}

/* The reserve for closing is a block like any other to the heap. */
inline std::string by_name(const std::string &heap_event)
{
    static const std::string SIZE = std::to_string(ClosingReserve::BYTES) + " large";
    const size_t at = heap_event.rfind(SIZE);
    return at == std::string::npos ? heap_event : heap_event.substr(0, at) + "reserve";
}

inline const Trace OPENED = { "resources for sample", "took reserve", "before sample", "page Sample", "build", "shown" };
inline const Trace CLOSED = { "freed reserve", "page released", "destroyed", "page gone", "resources back", "launcher" };

inline void expect_each_step_once()
{
    for (const char *step : { "freed reserve", "page released", "destroyed", "page gone", "resources back", "launcher" }) {
        EXPECT_EQ(times_traced(step), 1u);
    }
}

struct Watch {
    Watch()
    {
        s_script = Script();
        heap.on_event = [](const std::string &event) { trace().push_back(by_name(event)); };
    }
    ~Watch() { s_script = Script(); }

    FakeStage stage;
    FakeHeap heap;
    AppHost host{ stage, heap, NO_APPS };
    const AppDescription app = app_with(create_with_every_ability);
};

