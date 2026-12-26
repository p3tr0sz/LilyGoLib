/**
 * @file  wifi_resource.cpp
 * @brief The Wi-Fi gate, its runner and its two holders (wifi_resource.h). The runner's parts
 *        are per platform (wifi_runner.h).
 */
#include "../wifi_resource.h"

#include "services/web_desktop/web_link_gate.h"
#include "../wifi_runner.h"
#include "core/lifecycle/app_lease.h"
#include "core/lifecycle/lifecycle_log.h"
#include "core/lifecycle/pause_log.h"
#include "core/lifecycle/resource_chain.h"

#include <stdio.h>

static const app_resource_t s_web_link_wanted = { "Web desktop link", resource_gate_want_acquire,
                                                  resource_gate_want_release, &web_link_gate };

static PauseLog s_log = { "wifi", &wifi_gate, "" };
static const app_resource_t s_logged = { "Wi-Fi pause log", pause_log_back, pause_log_stopping, &s_log };

static const app_resource_t *const wifi_runner_parts[] = { &wifi_radio, &wifi_rejoin, &s_web_link_wanted, &s_logged,
                                                           NULL };
static const app_resource_t wifi_runner = { "Wi-Fi", resource_chain_acquire, resource_chain_release,
                                            (void *)wifi_runner_parts };

resource_gate_t wifi_gate = RESOURCE_GATE_INIT(&wifi_runner);

static const app_resource_t wifi_wanted = { "Wi-Fi", resource_gate_want_acquire, resource_gate_want_release,
                                            &wifi_gate };
static const app_resource_t *const wifi_wanted_list[] = { &wifi_wanted, NULL };

const app_resource_t wifi_required = { "Wi-Fi", resource_gate_require_acquire, resource_gate_require_release,
                                       &wifi_gate };
const app_resource_t *const wifi_app_resources[] = { &wifi_required, NULL };

static app_lease_t s_web_desktop = APP_LEASE_EMPTY;

static void want(app_lease_t *lease, const char *holder)
{
    if (app_lease_holds(lease)) return;
    resource_error_t error;
    if (app_lease_acquire(lease, wifi_wanted_list, &error)) return;
    char line[128];
    snprintf(line, sizeof(line), "Wi-Fi for %s: %s", holder, error.message);
    lifecycle_log(line);
}

void wifi_want_for_web_desktop(void)
{
    want(&s_web_desktop, "the web desktop");
}

void wifi_unwant_for_web_desktop(void)
{
    app_lease_release(&s_web_desktop);
}

void wifi_retry(uint32_t now_ms)
{
    resource_gate_retry(&wifi_gate, now_ms);
    resource_gate_retry(&web_link_gate, now_ms);
}
