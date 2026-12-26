/**
 * @file  nfc_resource.h
 * @brief The NFC front-end (the ST25R3916 and the LilyGoNfc service) and who holds it: an NFC app
 *        on the watch or the web desktop's reader, one at a time — and the watch UI wins.
 *
 * Holding it is ownership only. The holder still switches the field on and off itself
 * (hw_start_nfc_discovery / hw_start_nfc_emulation … hw_stop_nfc), so the field is up only while
 * it reads or emulates. When the last holder lets go, the service is stopped and the chip powered
 * off, whatever the holder left running.
 *
 *   nfc_app_resources  AppDescription::resources of NFC and NFC Card: an open app holds NFC until it closes
 *   nfc_owner          who holds it, for the web desktop's own claim (web_tool_nfc.cpp), which
 *                      lets go when a watch app wants NFC
 *   nfc_resource       the counted front-end, "NFC" (its holders: GET /api/_dev/resources)
 */
#pragma once

#include "core/lifecycle/app_resource.h"
#include "core/lifecycle/owner_claim.h"

extern const app_resource_t nfc_resource;
extern claimed_resource_t nfc_owner;
extern const app_resource_t *const nfc_app_resources[];

/* The front-end itself, per platform (nfc_resource_esp.cpp, nfc_resource_sim.cpp): taking it is
 * ownership only; giving it back stops the service and powers the chip off. */
extern const app_resource_t nfc_front_end;
