/**
 * @file  resource_scope.h
 * @brief Resources held for one C++ scope (a web tool's job, a scan) and given back when it ends.
 *
 *   ResourceScope bluetooth(bluetooth_stack_resources);
 *   if (!bluetooth.ok()) return fail(bluetooth.error());
 *   scan();
 *   // given back here
 *
 * Like every acquire and release, it must be built and destroyed on the UI thread. Code on
 * another thread (web request handlers, scan tasks) uses the web wrapper that marshals through
 * web_ui_run instead.
 */
#pragma once

#include "app_lease.h"

class ResourceScope {
public:
    explicit ResourceScope(const app_resource_t *const *resources)
        : ok_(app_lease_acquire(&lease_, resources, &error_))
    {
    }

    ~ResourceScope()
    {
        app_lease_release(&lease_);
    }

    ResourceScope(const ResourceScope &) = delete;
    ResourceScope &operator=(const ResourceScope &) = delete;

    bool ok() const { return ok_; }

    /* Why the resources could not be taken; "" when ok(). */
    const char *error() const { return error_.message; }

private:
    app_lease_t lease_ = APP_LEASE_EMPTY;   /* declared before ok_: initialised first */
    resource_error_t error_ = {};
    bool ok_;
};
