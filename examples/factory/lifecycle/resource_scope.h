/**
 * @file  resource_scope.h
 * @brief Resources held for one C++ scope (a web tool's job, a scan) and given back when it ends.
 *
 *   ResourceScope bluetooth(bluetooth_web_tool_resources);
 *   if (!bluetooth.ok()) return fail(bluetooth.error());
 *   scan();
 *   // given back here
 *
 * Build and destroy it on the UI thread, unless every resource in the list is safe off it — a
 * locked resource (locked_resource.h) such as the Bluetooth stack, which the web BLE scan takes
 * from its own task.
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
