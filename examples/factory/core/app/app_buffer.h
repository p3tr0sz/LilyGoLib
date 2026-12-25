/**
 * @file  app_buffer.h
 * @brief Working memory an app declares, so it exists only while the app is open.
 *
 * The app lists its buffers in its description. The shell allocates all of them before the app is
 * created, refuses to open it when one does not fit, and frees them after it closed.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>

enum class MemoryKind : uint8_t {
    Internal,       /* fast, scarce, what radios and DMA need */
    Large,          /* PSRAM: slower, plenty; never internal RAM instead */
};

struct AppBuffer {
    const char *name;       /* for the refusal, "Not enough memory for the spectrum": at most 24 letters */
    size_t bytes;           /* the block starts at a multiple of 4, as from malloc() */
    MemoryKind kind;
};

/* The buffers of the open app, in the order it declared them. They are there until the app is destroyed and its
 * page deleted, so a canvas may draw on one and a destructor may use it. */
class AppMemory {
public:
    virtual void *buffer(size_t index) const = 0;   /* zeroed; nullptr past the last one */

protected:
    ~AppMemory() = default;
};
