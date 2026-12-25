/**
 * @file  one_owner_part.h
 * @brief A part of the watch that one owner at a time uses (the microphone, the speaker, the LoRa radio):
 *        the open app or the web desktop, never both.
 *
 * Holding it is ownership only: the holder still switches the part on and off itself. An app declares one of
 * the two descriptors in AppDescription::resources and holds the part until it closes; nobody can ask it to
 * let go.
 *
 *   for_apps           asks another holder to let go first (Recorder: the web desktop's recording ends)
 *   for_apps_if_free   asks nobody: refused while another holds it (Mic: the recording goes on)
 *
 * The web desktop holds it through a PartHold (part_hold.h). `counted` has the number of holders, for
 * GET /api/_dev/resources. UI thread, like every resource.
 */
#pragma once

#include "owner_claim.h"
#include "resource_counter.h"

struct OneOwnerPart {
    constexpr explicit OneOwnerPart(const char *name);
    OneOwnerPart(const OneOwnerPart &) = delete;
    OneOwnerPart &operator=(const OneOwnerPart &) = delete;

    bool is_held_by_app() const { return owner.holder == &app_claim; }

    app_resource_t ownership;          /* the part itself; refused only by refusal_switch.h */
    resource_counter_t counter;
    app_resource_t counted;
    claimed_resource_t owner;
    owner_claim_t app_claim;
    app_resource_t for_apps;
    app_resource_t for_apps_if_free;
};

bool one_owner_part_take(const app_resource_t *self, resource_error_t *error);
void one_owner_part_give_back(const app_resource_t *self);

constexpr OneOwnerPart::OneOwnerPart(const char *name)
    : ownership{ name, one_owner_part_take, one_owner_part_give_back, nullptr },
      counter{ &ownership, { 0 } },
      counted{ name, resource_counter_acquire, resource_counter_release, &counter },
      owner{ &counted, nullptr },
      app_claim{ &owner, "an app on the watch", nullptr },
      for_apps{ name, owner_claim_acquire, owner_claim_release, &app_claim },
      for_apps_if_free{ name, owner_claim_acquire_if_free, owner_claim_release, &app_claim }
{
}
