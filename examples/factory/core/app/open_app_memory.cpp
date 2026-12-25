#include "open_app_memory.h"

#include "memory_declaration.h"

#include <stdio.h>

/* Up for what is needed and down for what there is, so that a refusal never shows the same number twice. */
static unsigned needed_kb(size_t bytes)
{
    return (unsigned)(bytes / 1024 + (bytes % 1024 ? 1 : 0));
}

static unsigned free_kb(size_t bytes)
{
    return (unsigned)(bytes / 1024);
}

bool OpenAppMemory::take(const AppDescription &app, MemoryRefusal &refusal)
{
    if (const char *mistake = memory_declaration_mistake(app)) {
        snprintf(refusal.text, sizeof(refusal.text), "This app has a fault: %s.", mistake);
        return false;
    }
    if (has_needed(app, refusal) && take_reserve(refusal) && take_buffers(app, refusal) && has_room_for_page(refusal)) {
        return true;
    }
    give_back();
    return false;
}

void OpenAppMemory::give_back()
{
    free_reserve();
    buffers_.free_all();
}

bool OpenAppMemory::has_needed(const AppDescription &app, MemoryRefusal &refusal)
{
    if (!app.min_free_internal && !app.min_largest_internal) return true;   /* looking walks the whole heap */
    const internal_ram_t now = heap_.internal_ram();
    if (now.free < app.min_free_internal) {
        snprintf(refusal.text, sizeof(refusal.text), "Not enough memory (%u KB free, %u KB needed).",
                 free_kb(now.free), needed_kb(app.min_free_internal));
        return false;
    }
    if (now.largest < app.min_largest_internal) {
        snprintf(refusal.text, sizeof(refusal.text), "Not enough memory in one piece (%u KB free, %u KB needed).",
                 free_kb(now.largest), needed_kb(app.min_largest_internal));
        return false;
    }
    return true;
}

/* Before the buffers, so that they cannot take the last of it. */
bool OpenAppMemory::take_reserve(MemoryRefusal &refusal)
{
    if (reserve_.take()) return true;
    snprintf(refusal.text, sizeof(refusal.text), "Not enough memory to open it safely (%u KB needed).",
             needed_kb(ClosingReserve::BYTES));
    return false;
}

bool OpenAppMemory::take_buffers(const AppDescription &app, MemoryRefusal &refusal)
{
    const AppBuffer *missing = buffers_.allocate(app.buffers, app.buffer_count);
    if (!missing) return true;
    snprintf(refusal.text, sizeof(refusal.text), "Not enough memory for the %s (%u KB needed).", missing->name,
             needed_kb(missing->bytes));
    return false;
}

/* Last, because the page has to do with what the buffers leave. */
bool OpenAppMemory::has_room_for_page(MemoryRefusal &refusal)
{
    if (heap_.has_large(ROOM_FOR_PAGE)) return true;
    snprintf(refusal.text, sizeof(refusal.text), "Not enough memory for its screen (%u KB needed).",
             needed_kb(ROOM_FOR_PAGE));
    return false;
}
