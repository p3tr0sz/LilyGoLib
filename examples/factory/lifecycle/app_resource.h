/**
 * @file  app_resource.h
 * @brief A resource an app holds while it is open: a name plus acquire and release.
 *
 * Bigger resources are composed from ready-made acquire/release pairs that keep their state in
 * `context` — a counter (resource_counter.h), a list (resource_chain.h), … — never from flags.
 * Acquire and release run on the UI (LVGL) thread; web code goes through web_ui_run.
 */
#pragma once

#include <stddef.h>

/* One line a person can read, e.g. "Not enough memory for Bluetooth (31 KB free)." */
typedef struct {
    char message[80];
} resource_error_t;

typedef struct app_resource app_resource_t;

struct app_resource {
    const char *name;                                                       /* "Bluetooth" */
    bool (*acquire)(const app_resource_t *self, resource_error_t *error);   /* false: error says why */
    void (*release)(const app_resource_t *self);                            /* never fails */
    void *context;                                                          /* the block's own state */
};

/* printf into error->message; does nothing when error is NULL. */
void resource_error_set(resource_error_t *error, const char *format, ...)
    __attribute__((format(printf, 2, 3)));

void resource_error_clear(resource_error_t *error);
