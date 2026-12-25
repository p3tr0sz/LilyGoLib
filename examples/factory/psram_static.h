/**
 * @file      psram_static.h
 * @brief     Big static buffers that live in PSRAM instead of internal RAM.
 *
 * Internal RAM is what the radios need: the Bluetooth controller and Wi-Fi take
 * their memory from it and fail (the BLE controller by rebooting the watch) when
 * it runs short. A plain `static T buf[N];` sits in internal .bss whether or not
 * its app ever runs. Declare it instead as
 *
 *     static T (&buf)[N] = psram_array<T, N>();
 *
 * and the array is allocated in PSRAM at start-up, zeroed (or default
 * constructed) like a static one. `buf` is still an array: indexing, sizeof(buf),
 * passing it as a pointer and range-for are unchanged. For one object:
 *
 *     static T &obj = psram_object<T>();
 *
 * Falls back to the normal heap where there is no PSRAM (or on the simulator).
 * The storage is never freed, as a static would not be.
 *
 * These allocations run as static initialisers, before app_main(). The Arduino
 * core only brings PSRAM up later, in initArduino(), so the helper brings it up
 * itself on first use; without that every one of these buffers would quietly
 * land in internal RAM. psram_static_fallback_bytes() says how much did.
 */
#pragma once

/* malloc()/new blocks of at least this many bytes are tried in PSRAM first; only
 * smaller ones stay in internal RAM. The core's default is 4096
 * (CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL), which leaves every ordinary string,
 * vector and JSON buffer in the internal heap the radios need, where the
 * long-lived ones also split up its largest free block. Driver, task-stack and
 * DMA allocations ask for internal RAM by capability and are not affected.
 * Applied once at the top of setup(). */
#define PSRAM_MALLOC_THRESHOLD  64

#include <stddef.h>
#include <stdlib.h>
#include <new>
#include <type_traits>
#ifdef ARDUINO
#include <esp_heap_caps.h>
#include <esp32-hal-psram.h>
#endif

/* One counter for the whole program (an inline function's static is shared by
 * every file that includes this header). Zero-initialised, so it is valid
 * before any constructor has run. */
inline size_t &psram_static_fallback_counter()
{
    static size_t bytes = 0;
    return bytes;
}

/* Bytes of "PSRAM" statics that are in internal RAM instead, because PSRAM was
 * missing or full when they were allocated. 0 on a healthy watch and on the
 * simulator. Shown as mem.psram_static_fallback in /api/monitor. */
inline size_t psram_static_fallback_bytes()
{
    return psram_static_fallback_counter();
}

static inline void *psram_static_alloc(size_t bytes)
{
    void *p = NULL;
#ifdef ARDUINO
    /* Idempotent: the first static initialiser to get here starts PSRAM and adds
     * it to the heap, and the core's own call in initArduino() then returns at
     * once. It needs no scheduler, and the second core is still parked. */
    psramInit();
    p = heap_caps_calloc(1, bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!p) psram_static_fallback_counter() += bytes;
#endif
    if (!p) p = calloc(1, bytes);
    if (!p) abort();    /* as a static that does not fit: no way to go on */
    return p;
}

template <typename T, size_t N>
static inline T (&psram_array())[N]
{
    using E = typename std::remove_all_extents<T>::type;
    void *p = psram_static_alloc(sizeof(T[N]));
    if (!std::is_trivially_default_constructible<E>::value) {
        E *e = static_cast<E *>(p);
        const size_t count = sizeof(T[N]) / sizeof(E);
        for (size_t i = 0; i < count; i++) new (&e[i]) E();
    }
    return *reinterpret_cast<T (*)[N]>(p);
}

template <typename T>
static inline T &psram_object()
{
    void *p = psram_static_alloc(sizeof(T));
    return *new (p) T();
}
