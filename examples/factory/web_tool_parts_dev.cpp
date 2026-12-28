/**
 * @file  web_tool_parts_dev.cpp
 * @brief Simulator only: /api/_dev/parts makes the card, the player or the LoRa radio slow, lets the watch walk and says
 *        what the radio does, so the tests reach the moments in which an app takes a part from the web desktop
 *        (docs/web-api.md, Test hooks). Never built for the watch.
 */
#include "web_tools.h"

#if FACTORY_WEB && !defined(ARDUINO)

#include "services/steps/steps.h"
#include "web_internal.h"

#define MOST 10000

static const struct {
    const char *key;
    void (*set)(int ms);
} VALUES[] = {
    { "card_ms", web_plat_sim_slow_card },
    { "player_stop_ms", web_hw_sim_player_stop_ms },
    { "lora_send_ms", web_hw_sim_send_ms },
    { "mic_silent_ms", web_hw_sim_mic_silent_ms },
    { "walk_steps", [](int steps) { web_ui_call([steps] { walk_in_simulator(steps); }); } },
};

static void set_values(web_req_t *r)
{
    std::string body;
    if (!tools_read_json(r, body, 256)) return;
    double number;
    for (const auto &value : VALUES) {
        if (!web_json_has(body, value.key)) continue;
        if (!web_json_get_num(body, value.key, &number) || number < 0 || number > MOST) {
            web_resp_error(r, 400, "bad_request", "card_ms, player_stop_ms, lora_send_ms, mic_silent_ms, walk_steps: 0-10000");
            return;
        }
        value.set((int)number);
    }
    web_resp_ok(r);
}

bool web_parts_dev_handle(web_req_t *r)
{
    if (tools_is(r, "POST", "/api/_dev/parts")) return set_values(r), true;
    if (!tools_is(r, "GET", "/api/_dev/parts")) return false;
    const web_hw_sim_radio_t radio = web_hw_sim_radio();
    web_resp_json(r, 200, std::string("{\"lora\":{\"receiving\":") + (radio.receiving ? "true" : "false") +
                              ",\"sent\":" + tools_int(radio.sent) + "}}");
    return true;
}

#endif /* FACTORY_WEB && !ARDUINO */
