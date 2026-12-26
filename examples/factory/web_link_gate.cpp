/**
 * @file  web_link_gate.cpp
 * @brief The gate of the web desktop's network link (web_link_gate.h).
 */
#include "services/web_desktop/web_link_gate.h"

#include "services/wifi/wifi_runner.h"            /* web_link_goes_with_wifi */
#include "core/lifecycle/pause_log.h"
#include "core/lifecycle/refusal_switch.h"
#include "core/lifecycle/resource_chain.h"
#include "web_server.h"
#if FACTORY_WEB
#include "web_requests.h"
#endif

/* ---------------------------------------------------------------- the link */

static bool server_link_up()
{
#if FACTORY_WEB
    return web_server_link_up();
#else
    return true;
#endif
}

/* Does nothing while the link is not down, as at boot, where the server starts by itself just after. */
static bool link_up(const app_resource_t *self, resource_error_t *error)
{
    if (!refusal_switch_take(self->name) && server_link_up()) return true;
    resource_error_set(error, "The web desktop couldn't get back online.");
    return false;
}

static void link_down(const app_resource_t *)
{
    if (!resource_gate_hushed_by(&web_link_gate) && !web_link_goes_with_wifi()) return;
#if FACTORY_WEB
    web_server_link_down();
#endif
}

static const app_resource_t s_link = { "Web desktop link", link_up, link_down, nullptr };

static PauseLog s_log = { "web desktop", &web_link_gate, "" };
static const app_resource_t s_logged = { "Web desktop pause log", pause_log_back, pause_log_stopping, &s_log };

static const app_resource_t *const s_runner_parts[] = { &s_link, &s_logged, nullptr };
static const app_resource_t s_runner = { "Web desktop link", resource_chain_acquire, resource_chain_release,
                                         (void *)s_runner_parts };

resource_gate_t web_link_gate = RESOURCE_GATE_INIT(&s_runner);

/* ---------------------------------------------------------------- before a pause */

static bool ask_requests(const app_resource_t *, resource_error_t *error)
{
#if FACTORY_WEB
    return web_requests_may_end(error);
#else
    (void)error;
    return true;
#endif
}

static void forget_question(const app_resource_t *)
{
}

static bool drop_link(const app_resource_t *, resource_error_t *error)
{
#if FACTORY_WEB
    return !resource_gate_running(&web_link_gate) || web_server_try_link_down(error);
#else
    (void)error;
    return true;
#endif
}

/* After a pause the gate has brought the link back already, or goes on trying. It runs with the link down only when the
 * pause was refused after drop_link(). A server that does not start then becomes the gate's, which tries it again. */
static void take_link_back(const app_resource_t *)
{
    static constexpr const char *A_REFUSED_PAUSE = "a refused pause";
    if (!resource_gate_running(&web_link_gate) || server_link_up()) return;
    if (resource_gate_hush(&web_link_gate, A_REFUSED_PAUSE, nullptr)) resource_gate_unhush(&web_link_gate, A_REFUSED_PAUSE);
}

const app_resource_t web_link_may_drop = { "Web desktop requests", ask_requests, forget_question, nullptr };
const app_resource_t web_link_dropped = { "Web desktop server", drop_link, take_link_back, nullptr };
