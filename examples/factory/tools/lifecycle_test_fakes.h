/**
 * @file  lifecycle_test_fakes.h
 * @brief Fake resources for the lifecycle host tests: each acquire and release is written to one
 *        shared call log ("+A +B -A"), and a fake can be told to refuse.
 */
#pragma once

#include "../lifecycle/app_resource.h"

struct fake_resource_t {
    app_resource_t resource;     /* name, fake acquire/release, context = this fake */
    bool refuse;                 /* acquire fails while set */
    const char *refusal;         /* the message a refusal gives; NULL leaves it empty */
    int acquired;                /* acquires that succeeded minus releases */
};

/* A fake named `name` that accepts; the call log is not touched. */
void fake_init(fake_resource_t *fake, const char *name);

/* "+A +B -A": every acquire (+) and release (-) since the last clear, refused ones as "!A". */
const char *fake_calls(void);
void fake_calls_clear(void);
