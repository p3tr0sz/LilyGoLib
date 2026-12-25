/**
 * @file  sample_app.cpp
 * @brief The smallest app that uses the whole app contract: a page drawn by the shell, back handled
 *        inside, a sub-page, work on a thread, a timer and a button that closes the app. Later apps
 *        can copy how it closes: every member gives back what it took, so there is no cleanup
 *        function, and closing is the same whatever the app was doing, half built too. Nothing of it
 *        outlives it: what it needs from outside comes in through the constructor of its screen.
 */
#include "sample_app.h"

#include "ui/sample_screen.h"

#if defined(ARDUINO_T_WATCH_S3_ULTRA) && !defined(ARDUINO)

AppInstance create_sample(const AppContext &context, SampleProbe &probe)
{
    auto screen = std::make_unique<SampleScreen>(context.closer, probe);
    AppInstance instance;
    instance.back = screen.get();
    instance.screen = std::move(screen);
    return instance;
}

AppDescription sample_app(AppInstance (*create)(const AppContext &), const app_resource_t *const *resources)
{
    AppDescription app = {};
    app.id = "sample";
    app.name = "Sample";
    app.summary = "Only for the tests.";
    app.category = AppCategory::Tools;
    app.create = create;
    app.resources = resources;
    return app;
}

#endif
