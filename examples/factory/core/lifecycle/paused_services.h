/**
 * @file  paused_services.h
 * @brief The services an app wants to rest while it is open, as the first entry of its list of resources:
 *
 *   static constexpr PausedServices quiet(Service::BackgroundScans | Service::WebDesktop);
 *   const app_resource_t *const scanner_app_resources[] = { &quiet.while_open, &bluetooth_resource, NULL };
 *
 * First, because what comes after it needs what they give back: memory, the radio, the speaker. The app chooses the
 * services and never the order: SERVICE_PAUSES has it. Every question is asked before anything stops; then they pause
 * in that order and come back in reverse. When one refuses, the app does not open and what was paused comes back.
 * An app must not pause what it uses itself (paused_services_problem). Nothing is saved: after a restart all of them
 * run. UI thread.
 */
#pragma once

#include "app_resource.h"

#include <stddef.h>
#include <stdint.h>

enum class Service : uint8_t {
    BackgroundScans = 1 << 0,       /* scans of the web desktop, Sentinel and Wardrive */
    Audio = 1 << 1,                 /* every sound */
    WebDesktop = 1 << 2,            /* its connection only: rules and tools stay, Wi-Fi stays on */
    WiFi = 1 << 3,                  /* takes the web desktop with it */
};

struct Services {
    constexpr Services(Service one) : bits(static_cast<uint8_t>(one)) {}
    constexpr explicit Services(uint8_t several) : bits(several) {}
    constexpr bool has(Service one) const { return bits & static_cast<uint8_t>(one); }

    uint8_t bits;
};

constexpr Services operator|(Services a, Services b)
{
    return Services(static_cast<uint8_t>(a.bits | b.bits));
}

/* The one above is not considered for two plain values. */
constexpr Services operator|(Service a, Service b)
{
    return Services(a) | Services(b);
}

struct ServicePause {
    Service service;
    const char *name;                       /* "web_desktop", in GET /api/_dev/resources */
    const app_resource_t *question;         /* refuses without changing anything; NULL: nothing to ask */
    const app_resource_t *paused;
    const app_resource_t *used_by[2];       /* what an app that uses the service holds; NULL: free */
};

/* In the order they pause: each uses only those after it. services/service_pauses/hal/service_pauses.cpp. */
#define SERVICE_PAUSE_COUNT 4
extern const ServicePause SERVICE_PAUSES[SERVICE_PAUSE_COUNT];

bool paused_services_acquire(const app_resource_t *self, resource_error_t *error);
void paused_services_release(const app_resource_t *self);

/* `while_open` points at its own object, so it has to be a global or static. */
struct PausedServices {
    constexpr explicit PausedServices(Services chosen)
        : services(chosen), while_open{ "Paused services", paused_services_acquire, paused_services_release, this }
    {
    }
    PausedServices(const PausedServices &) = delete;
    PausedServices &operator=(const PausedServices &) = delete;

    Services services;
    app_resource_t while_open;
};

/* What the owner of this list pauses, or NULL when it pauses nothing. */
const PausedServices *paused_services_of(const app_resource_t *const *resources);

/* What is wrong with this list, or NULL: a pause that is not first, or of something the app uses itself. */
const char *paused_services_problem(const app_resource_t *const *resources);
