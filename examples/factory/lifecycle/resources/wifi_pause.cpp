/**
 * @file  wifi_pause.cpp
 * @brief What comes before every pause of Wi-Fi (wifi_pause.h).
 */
#include "wifi_pause.h"

#include "web_link_gate.h"
#include "wifi_runner.h"
#include "../resource_chain.h"
#include "../stop_first.h"

#include "../../hal_interface.h"   /* FACTORY_WEB */
#if FACTORY_WEB
#include "../../web_tools.h"       /* tools_wifi_owner */
#endif

/* The web Wi-Fi tool holding the radio ("Wi-Fi Sniffer"), or nullptr. */
static const char *wifi_tool_holder()
{
#if FACTORY_WEB
    return tools_wifi_owner();
#else
    return nullptr;
#endif
}

static const stop_first_t s_wifi_tools = { wifi_tool_holder };
static const app_resource_t s_tools_stopped = { "Wi-Fi tools", stop_first_acquire, stop_first_release,
                                                (void *)&s_wifi_tools };
static const app_resource_t *const s_questions[] = { &s_tools_stopped, &web_link_may_drop, nullptr };

const app_resource_t wifi_may_pause = { "Wi-Fi", resource_chain_acquire, resource_chain_release, (void *)s_questions };

static bool end_requests(const app_resource_t *, resource_error_t *error)
{
    return !web_link_goes_with_wifi() || web_link_requests_ended.acquire(&web_link_requests_ended, error);
}

static void allow_requests(const app_resource_t *)
{
    if (web_link_goes_with_wifi()) web_link_requests_ended.release(&web_link_requests_ended);
}

const app_resource_t wifi_requests_ended = { "Web desktop requests", end_requests, allow_requests, nullptr };
