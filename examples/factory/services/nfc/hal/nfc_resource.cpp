/**
 * @file  nfc_resource.cpp
 * @brief The NFC front-end, counted, with one owner at a time (nfc_resource.h).
 */
#include "../nfc_resource.h"

#include "core/lifecycle/resource_counter.h"

static resource_counter_t s_front_end_holders = { &nfc_front_end, {0} };
const app_resource_t nfc_resource = { "NFC", resource_counter_acquire, resource_counter_release,
                                      &s_front_end_holders };

claimed_resource_t nfc_owner = { &nfc_resource, NULL };

/* An open app holds NFC until its back handler has stopped the field and menu_show() returns the
 * lease: nobody can ask it to let go. */
static const owner_claim_t s_watch_app_claim = { &nfc_owner, "an app on the watch", NULL };
static const app_resource_t s_nfc_for_watch_apps = { "NFC", owner_claim_acquire, owner_claim_release,
                                                     (void *)&s_watch_app_claim };

const app_resource_t *const nfc_app_resources[] = { &s_nfc_for_watch_apps, NULL };
