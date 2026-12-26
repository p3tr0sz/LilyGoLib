/**
 * @file  nfc_resource_esp.cpp
 * @brief The watch's NFC front-end (nfc_resource.h): taken as ownership only, given back by
 *        stopping the LilyGoNfc service and powering the ST25R3916 off.
 */
#ifdef ARDUINO

#include "../nfc_resource.h"

#include "core/lifecycle/lifecycle_log.h"
#include "hal_interface.h"   /* hw_stop_nfc */

/* The chip stays as it is: the holder powers it and turns the field on when asked — NFC for a
 * read (the field stays off until Read card), NFC Card while sharing, the web desktop's scan. */
static bool front_end_acquire(const app_resource_t *self, resource_error_t *error)
{
    (void)self;
    (void)error;
    return true;
}

static void front_end_release(const app_resource_t *self)
{
    (void)self;
    hw_stop_nfc();     /* stops a read or an emulation still running (else nothing), powers off */
    lifecycle_log("NFC stopped and powered off");
}

const app_resource_t nfc_front_end = { "NFC", front_end_acquire, front_end_release, NULL };

#endif /* ARDUINO */
