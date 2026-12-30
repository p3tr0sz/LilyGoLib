/**
 * @file      web_tool_ota.cpp
 * @brief     Firmware update (docs/web-api.md, "Firmware update"): stream a .bin into the spare
 *            slot, verify it, then commit (restart into it) or roll back. What may start next is
 *            decided in services/firmware_update/; this module streams the body, reports progress
 *            and restarts the watch only after a change of the slot that worked.
 *
 *            Able to brick the watch: the desktop confirms twice and checks the file first.
 */
#include "web_requests.h"
#include "web_tools.h"
#include "services/firmware_update/firmware_update.h"
#include "services/power/power.h"
#include "services/steps/steps.h"

#if FACTORY_WEB

#include <string.h>
#include <memory>

static constexpr size_t PIECE = 4096;               /* the flash erases as much at once */
static constexpr uint32_t EVENT_EVERY_MS = 300;

static const char *state_name(UpdateState state)
{
    switch (state) {
    case UpdateState::Writing: return "writing";
    case UpdateState::Ready: return "ready";
    case UpdateState::Failed: return "error";
    case UpdateState::Idle:
    case UpdateState::Restarting: break;
    }
    return "idle";
}

static std::string ota_json(void)
{
    const FirmwareUpdateStatus update = firmware_update().status();
    std::string j = "{\"slot\":";
    web_json_str(j, update.running_slot);
    j += ",\"other_slot\":";
    web_json_str(j, update.spare_slot);
    j += std::string(",\"state\":\"") + state_name(update.state) + "\"";
    j += ",\"progress\":{\"done\":" + tools_int(update.done) + ",\"total\":" + tools_int(update.total) + "}";
    j += ",\"error\":";
    if (update.error) web_json_str(j, update.error); else j += "null";
    j += ",\"can_rollback\":";
    j += update.can_roll_back ? "true" : "false";
    return j + "}";
}

static void publish(void)
{
    web_events_publish("ota", ota_json().c_str());
}

/* Why the last step was refused; `otherwise` when the UI thread was too busy to take it. */
static std::string reason(const char *otherwise)
{
    const char *error = firmware_update().status().error;
    return error ? error : otherwise;
}

/* false: refused, and answered. */
static bool begin(web_req_t *r, size_t size, uint8_t first_byte)
{
    UpdateStart start = UpdateStart::Busy;
    web_ui_call([&] { start = firmware_update().begin(size, first_byte); });
    switch (start) {
    case UpdateStart::Started: return true;
    case UpdateStart::Busy: web_resp_error(r, 503, "busy", "the watch is busy; try again"); break;
    case UpdateStart::NoFirmware: web_resp_error(r, 400, "bad_image", reason("").c_str()); break;
    case UpdateStart::TooLarge: web_resp_error(r, 413, "too_large", reason("").c_str()); break;
    case UpdateStart::Refused: web_resp_error(r, 500, "internal", reason("").c_str()); break;
    }
    publish();
    return false;
}

/* The first `length` bytes are in `piece` already. Returns when the body or the update has ended; false: the UI thread was
 * too busy to write. */
static bool write_body(web_req_t *r, uint8_t *piece, int length)
{
    uint32_t last_event = tools_now_ms();
    for (; length > 0; length = r->read(r, reinterpret_cast<char *>(piece), PIECE)) {
        bool is_written = false;
        if (!web_ui_call([&] { is_written = firmware_update().write(piece, static_cast<size_t>(length)); })) return false;
        if (!is_written) return true;
        if (tools_now_ms() - last_event < EVENT_EVERY_MS) continue;
        last_event = tools_now_ms();
        publish();
    }
    return true;
}

static void upload_route(web_req_t *r)
{
    if (r->content_length <= 0) {
        web_resp_error(r, 400, "bad_request", "Content-Length required");
        return;
    }
    const UncutRequest whole("A firmware update is being written. Try again when it is done.");
    const PowerStaysOn until_written(RunningWork::Update);
    const std::unique_ptr<uint8_t[]> piece(new uint8_t[PIECE]);
    const int length = r->read(r, reinterpret_cast<char *>(piece.get()), PIECE);
    if (length <= 0) {
        web_resp_error(r, 400, "bad_image", "the upload was cut short");
        return;
    }
    if (!begin(r, static_cast<size_t>(r->content_length), piece[0])) return;
    publish();
    bool is_ready = false;
    if (!write_body(r, piece.get(), length) || !web_ui_call([&] { is_ready = firmware_update().finish(); })) {
        firmware_update().cut_off(UploadCut::WatchBusy);
        publish();
        web_resp_error(r, 503, "busy", reason("").c_str());
        return;
    }
    publish();
    if (!is_ready) {
        web_resp_error(r, 400, "bad_image", reason("the image did not verify").c_str());
        return;
    }
    web_resp_ok(r, ("\"size\":" + tools_int(r->content_length)).c_str());
}

/* Commit and roll back: the person is told before the watch goes, and it only goes when the other slot is chosen. */
static void change_slot(web_req_t *r, SlotChange (FirmwareUpdate::*change)(), const char *nothing_there)
{
    SlotChange result = SlotChange::Refused;
    if (!web_ui_call([&] { result = (firmware_update().*change)(); })) {
        web_resp_error(r, 503, "busy", "the watch is busy; try again");
        return;
    }
    if (result == SlotChange::NothingThere) {
        web_resp_error(r, 409, "conflict", nothing_there);
        return;
    }
    if (result == SlotChange::Refused) {
        web_plat_log("[web] OTA: %s", reason("").c_str());
        publish();
        web_resp_error(r, 500, "internal", reason("").c_str());
        return;
    }
    web_plat_log("[web] OTA: restarting into the other slot");
    web_resp_ok(r);
    web_ui_run([] {                                             /* after about a second */
        step_counter().save_now();
        firmware_update().restart();
    }, 2000);
    publish();                                                  /* only the simulator comes here */
}

static bool ota_handle(web_req_t *r)
{
    if (strcmp(r->path, "/api/ota") && strncmp(r->path, "/api/ota/", 9)) return false;
    if (tools_is(r, "GET", "/api/ota")) web_resp_json(r, 200, ota_json());
    else if (tools_is(r, "POST", "/api/ota/upload")) upload_route(r);
    else if (tools_is(r, "POST", "/api/ota/commit")) change_slot(r, &FirmwareUpdate::commit, "upload a firmware image first");
    else if (tools_is(r, "POST", "/api/ota/rollback")) change_slot(r, &FirmwareUpdate::roll_back, "nothing good to roll back to");
    else web_resp_error(r, 404, "not_found");
    return true;
}

static const char *const CAPS[] = { "ota", NULL };
const web_tool_t web_tool_ota = { CAPS, ota_handle, NULL, NULL, NULL };

#endif /* FACTORY_WEB */
