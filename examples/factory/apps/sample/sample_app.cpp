/**
 * @file  sample_app.cpp
 * @brief The smallest app that uses the whole app contract: a page drawn by the shell, back handled
 *        inside, a sub-page, work on a thread, a timer, a button that closes the app, and the memory it
 *        declares. Later apps can copy how it closes: every member gives back what it took, so there is no
 *        cleanup function, and closing is the same whatever the app was doing, half built too. Nothing of it
 *        outlives it: what it needs from outside comes in through the constructor of its screen.
 *
 * Not to be copied: the thread (application/background_work.h says why).
 */
#include "sample_app.h"

#include "ui/sample_screen.h"

#if defined(ARDUINO_T_WATCH_S3_ULTRA) && !defined(ARDUINO)

/* create_sample() takes them in this order. */
static constexpr AppBuffer BUFFERS[] = {
    { "readings", SampleMemory::READINGS, MemoryKind::Internal },
    { "filter", SampleMemory::READINGS, MemoryKind::Internal },
    { "picture", SampleMemory::PICTURE_BYTES, MemoryKind::Large },
};

AppInstance create_sample(const AppContext &context, SampleProbe &probe)
{
    const SampleMemory memory = { static_cast<uint8_t *>(context.memory.buffer(0)),
                                  static_cast<uint8_t *>(context.memory.buffer(1)), context.memory.buffer(2) };
    auto screen = std::make_unique<SampleScreen>(context.closer, probe, memory);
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
    app.buffers = BUFFERS;
    app.buffer_count = sizeof(BUFFERS) / sizeof(BUFFERS[0]);
    /* Less than its buffers take, so that a test can also run out of memory half way through them. A real app
     * states what it takes besides its buffers too. */
    app.min_free_internal = 6 * 1024;
    app.min_largest_internal = 3 * 1024;
    return app;
}

#endif
