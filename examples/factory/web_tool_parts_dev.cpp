/**
 * @file  web_tool_parts_dev.cpp
 * @brief Simulator only: /api/_dev/parts makes the card, the player or the LoRa radio slow and says what the
 *        radio does, so the tests reach the moments in which an app takes a part from the web desktop
 *        (docs/web-api.md, Test hooks). Never built for the watch.
 */
#include "web_tools.h"

#if FACTORY_WEB && !defined(ARDUINO)

#define SLOWEST_MS 10000

static const struct {
    const char *key;
    void (*set)(int ms);
} DELAYS[] = {
    { "card_ms", web_plat_sim_slow_card },
    { "player_stop_ms", web_hw_sim_player_stop_ms },
    { "lora_send_ms", web_hw_sim_send_ms },
    { "mic_silent_ms", web_hw_sim_mic_silent_ms },
};

static void set_delays(web_req_t *r)
{
    std::string body;
    if (!tools_read_json(r, body, 256)) return;
    double ms;
    for (const auto &delay : DELAYS) {
        if (!web_json_has(body, delay.key)) continue;
        if (!web_json_get_num(body, delay.key, &ms) || ms < 0 || ms > SLOWEST_MS) {
            web_resp_error(r, 400, "bad_request", "card_ms, player_stop_ms, lora_send_ms, mic_silent_ms: 0-10000");
            return;
        }
        delay.set((int)ms);
    }
    web_resp_ok(r);
}

bool web_parts_dev_handle(web_req_t *r)
{
    if (tools_is(r, "POST", "/api/_dev/parts")) return set_delays(r), true;
    if (!tools_is(r, "GET", "/api/_dev/parts")) return false;
    const web_hw_sim_radio_t radio = web_hw_sim_radio();
    web_resp_json(r, 200, std::string("{\"lora\":{\"receiving\":") + (radio.receiving ? "true" : "false") +
                              ",\"sent\":" + tools_int(radio.sent) + "}}");
    return true;
}

#endif /* FACTORY_WEB && !ARDUINO */
