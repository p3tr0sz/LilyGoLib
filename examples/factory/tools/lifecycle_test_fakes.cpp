#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_fakes.cpp
 * @brief Fake resources that log their calls (lifecycle_test_fakes.h).
 */
#include "lifecycle_test_fakes.h"

#include <string>

static std::string s_calls;

static void note(char sign, const char *name)
{
    if (!s_calls.empty()) s_calls += ' ';
    s_calls += sign;
    s_calls += name;
}

static bool fake_acquire(const app_resource_t *self, resource_error_t *error)
{
    fake_resource_t *fake = (fake_resource_t *)self->context;
    if (fake->refuse) {
        note('!', self->name);
        if (fake->refusal) resource_error_set(error, "%s", fake->refusal);
        return false;
    }
    note('+', self->name);
    fake->acquired++;
    return true;
}

static void fake_release(const app_resource_t *self)
{
    fake_resource_t *fake = (fake_resource_t *)self->context;
    note('-', self->name);
    fake->acquired--;
}

void fake_init(fake_resource_t *fake, const char *name)
{
    fake->resource.name = name;
    fake->resource.acquire = fake_acquire;
    fake->resource.release = fake_release;
    fake->resource.context = fake;
    fake->refuse = false;
    fake->refusal = nullptr;
    fake->acquired = 0;
}

const char *fake_calls(void)
{
    return s_calls.c_str();
}

void fake_calls_clear(void)
{
    s_calls.clear();
}

#endif /* LIFECYCLE_HOST_TEST */
