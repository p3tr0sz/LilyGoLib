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
#endif

static inline void *psram_static_alloc(size_t bytes)
{
    void *p = NULL;
#ifdef ARDUINO
    p = heap_caps_calloc(1, bytes, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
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
