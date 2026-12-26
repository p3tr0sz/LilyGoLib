/**
 * @file  announced_pause.h
 * @brief Pauses what a gate runs for one holder, without cutting anybody off: Wi-Fi for Bluetooth, the web desktop for
 *        the open app. In this order, and undone in reverse when a step refuses:
 *
 *   question    may it pause at all? Changes nothing, so a refusal costs nobody anything
 *   announce    tells whoever is about to lose it, while it still runs; not when it is off anyway
 *   work_ended  what uses it ends, with a limit
 *   hushed      the gate is hushed in the holder's name, which stops it
 *
 *   static constexpr AnnouncedPause s_pause(&wifi_gate, "Bluetooth", &wifi_may_pause, tell_the_desktop, &work_ended);
 *   const app_resource_t wifi_yields_to_bluetooth = s_pause.as_resource("Wi-Fi");
 *
 * When `work_ended` refuses, the listeners were told of a pause that does not come: they have to notice by themselves
 * that everything still runs. UI thread.
 */
#pragma once

#include "resource_chain.h"
#include "resource_gate.h"

/* Its descriptors point into it, so it has to be a global or static. */
struct AnnouncedPause {
    constexpr AnnouncedPause(resource_gate_t *paused_gate, const char *holder, const app_resource_t *question,
                             void (*announce_to)(const char *holder), const app_resource_t *work_ended);
    AnnouncedPause(const AnnouncedPause &) = delete;
    AnnouncedPause &operator=(const AnnouncedPause &) = delete;

    constexpr app_resource_t as_resource(const char *name) const;

    const resource_gate_t *gate;
    void (*announce)(const char *holder);
    app_resource_t announced;
    app_resource_t hushed;
    const app_resource_t *parts[5];
};

bool announced_pause_tell(const app_resource_t *self, resource_error_t *error);
void announced_pause_forget(const app_resource_t *self);

constexpr AnnouncedPause::AnnouncedPause(resource_gate_t *paused_gate, const char *holder, const app_resource_t *question,
                                         void (*announce_to)(const char *holder), const app_resource_t *work_ended)
    : gate(paused_gate), announce(announce_to),
      announced{ holder, announced_pause_tell, announced_pause_forget, this },
      hushed{ holder, resource_gate_hush_acquire, resource_gate_hush_release, paused_gate },
      parts{ question, &announced, work_ended, &hushed, nullptr }
{
}

constexpr app_resource_t AnnouncedPause::as_resource(const char *name) const
{
    return { name, resource_chain_acquire, resource_chain_release, const_cast<const app_resource_t **>(parts) };
}
