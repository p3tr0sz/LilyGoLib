/**
 * @file  owner_claim.h
 * @brief A counted resource that one owner at a time may hold: the watch's NFC apps or the web
 *        desktop's reader, never both.
 *
 * Each owner has its own descriptor (an owner_claim_t as an app_resource_t's context) over one
 * shared claimed_resource_t. The owner holding the resource can take it again (the counted
 * resource counts the holds). Another owner is refused — "NFC is in use by the web desktop." —
 * unless the holder can be asked to let go: then it is asked first, and the newcomer takes the
 * resource once it has. Who can be asked is data on the claim, not a mode:
 *
 *   claimed_resource_t nfc_owner = { &nfc_resource, NULL };     (nfc_resource: a resource_counter)
 *   static const owner_claim_t app_claim = { &nfc_owner, "an app on the watch", NULL };
 *   static const owner_claim_t web_claim = { &nfc_owner, "the web desktop", reader_stop };
 *   const app_resource_t nfc_for_apps = { "NFC", owner_claim_acquire, owner_claim_release,
 *                                         (void *)&app_claim };
 *
 * A newcomer that must not disturb the holder is another descriptor over the same claim, with
 * owner_claim_acquire_if_free: it is refused although the holder could let go (Mic does not end a
 * recording of the web desktop).
 *
 * Like every acquire and release, on the UI thread; a let_go runs there too, inside the
 * newcomer's acquire.
 */
#pragma once

#include "app_resource.h"

typedef struct owner_claim owner_claim_t;

typedef struct {
    const app_resource_t *counted;   /* a resource_counter resource: up while held, counts the holds */
    const owner_claim_t *holder;     /* the owner holding it now; NULL when nobody does */
} claimed_resource_t;

struct owner_claim {
    claimed_resource_t *resource;    /* shared by every owner of the resource */
    const char *owner;               /* who this is, as a refusal names it: "the web desktop" */
    void (*let_go)(void);            /* asks this owner to give the resource back now (it releases
                                        its claim); NULL: it can't be asked, it holds until done */
};

/* `self->context` is an owner_claim_t. */
bool owner_claim_acquire(const app_resource_t *self, resource_error_t *error);

/* The same, but another holder is never asked to let go. */
bool owner_claim_acquire_if_free(const app_resource_t *self, resource_error_t *error);

/* A release by an owner that does not hold the resource does nothing. */
void owner_claim_release(const app_resource_t *self);
