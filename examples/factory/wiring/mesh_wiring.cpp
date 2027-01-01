/**
 * @file  mesh_wiring.cpp
 * @brief See mesh_wiring.h.
 */
#include "mesh_wiring.h"

#include "core/lifecycle/watch_parts.h"
#include "services/lora_radio/lora_radio.h"
#include "services/mesh/mesh.h"
#include "services/mesh_phone/mesh_phone.h"
#include "ui_define.h"
#if FACTORY_WEB
#include "web_tools.h"
#endif

#include <chrono>
#include <new>
#include <thread>

using mesh::shared_node;

namespace {

/* In the list, for the desktop too, and on the display, which may go dark again while nobody is there. */
bool show(const char *title, const char *text)
{
    bool is_shown = true;
#if FACTORY_WEB
    try {
        web_notify_raise(title, text, "info", true, true);
    } catch (const std::bad_alloc &) {
        is_shown = false;
    }
#else
    ui_msg_pop_up(title, text);
#endif
    ui_msg_let_display_go_dark();
    return is_shown;
}

mesh::NewTextNotice &notice()
{
    static mesh::NewTextNotice notice({ [] { return !ui_msg_is_open(); }, show, lv_tick_get });
    return notice;
}

PartHold &radio_hold()
{
    static PartHold hold(lora_radio_part, "Mesh in the background", [] { shared_node().give_way(); });
    return hold;
}

void poll_node()
{
    shared_node().poll();
#ifndef ARDUINO
    poll_simulated_phone_link();
#endif
}

/* lv_delay_ms() would keep the processor busy. */
void wait_ms(uint32_t ms)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

}   // namespace

/* Never destroyed: when the simulator quits, what it uses may have gone before. */
mesh::SharedNode &mesh::shared_node()
{
    static SharedNode &node = *new SharedNode({ can_be_a_node(), radio_hold(), lora_radio_part.for_apps, app_heap(), this_watch, notice(),
                                                wait_ms, lv_tick_get });
    return node;
}

mesh::Notice &mesh::new_text_notice()
{
    return notice();
}

void mesh_start()
{
    static lv_timer_t *timer = lv_timer_create([](lv_timer_t *) { poll_node(); }, mesh::MeshSession::TICK_MS, nullptr);
    LV_UNUSED(timer);
    keep_lora_radio_on_in_sleep({ [] { return shared_node().is_needed_asleep(); }, [] { return shared_node().sleeps_on(); } });
}

void mesh_save() { shared_node().save(); }
bool is_mesh_listening() { return shared_node().is_listening(); }
bool is_mesh_waiting_for_radio() { return shared_node().is_waiting_for_radio(); }
bool must_mesh_stay_awake() { return shared_node().must_stay_awake(); }
