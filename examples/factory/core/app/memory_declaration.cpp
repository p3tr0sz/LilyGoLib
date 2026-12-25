#include "memory_declaration.h"

#include "app_buffers.h"

#include <string.h>

/* What an ESP32-S3 has of each kind at all. More than that is a slip in a sum, or one that overflowed. */
static constexpr size_t INTERNAL_OF_THE_CHIP = 512 * 1024;
static constexpr size_t LARGE_OF_THE_BOARDS = 8 * 1024 * 1024;

static const char *mistake_in_buffer(const AppBuffer &buffer)
{
    if (!buffer.name || !buffer.name[0]) return "a buffer has no name";
    if (strlen(buffer.name) > LONGEST_BUFFER_NAME) return "a buffer's name is too long";
    if (buffer.bytes == 0) return "a buffer has no size";
    return nullptr;
}

/* Takes it off what is left of its kind; never below 0, so nothing overflows. */
static bool fits(const AppBuffer &buffer, size_t &internal_left, size_t &large_left)
{
    size_t &left = buffer.kind == MemoryKind::Internal ? internal_left : large_left;
    if (buffer.bytes > left) return false;
    left -= buffer.bytes;
    return true;
}

static const char *mistake_in_buffers(const AppDescription &app)
{
    if (!app.buffers != !app.buffer_count) return "its buffers and their count differ";
    if (app.buffer_count > AppBuffers::MOST) return "it has too many buffers";
    /* Its page is its own and outlives the closing, and with it whatever points into a buffer. */
    if (app.buffers && app.frame == AppFrame::OldApp) return "an old app cannot have buffers";
    size_t internal_left = INTERNAL_OF_THE_CHIP, large_left = LARGE_OF_THE_BOARDS;
    for (size_t i = 0; i < app.buffer_count; i++) {
        if (const char *mistake = mistake_in_buffer(app.buffers[i])) return mistake;
        if (!fits(app.buffers[i], internal_left, large_left)) return "its buffers never fit";
    }
    return nullptr;
}

const char *memory_declaration_mistake(const AppDescription &app)
{
    if (app.min_free_internal > INTERNAL_OF_THE_CHIP || app.min_largest_internal > INTERNAL_OF_THE_CHIP) {
        return "it needs more than there ever is";
    }
    if (app.min_free_internal && app.min_free_internal < app.min_largest_internal) {
        return "it needs more in one piece than in all";
    }
    return mistake_in_buffers(app);
}
