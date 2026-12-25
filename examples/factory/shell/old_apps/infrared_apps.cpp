/**
 * @file  infrared_apps.cpp
 * @brief Infrared apps that are not rewritten yet (old_app.h).
 */
#include "old_app.h"

#include "services/board/board.h"

LV_IMG_DECLARE(img_ir_remote);
LV_IMG_DECLARE(img_ir_recv);

extern const AppDescription ir_send_app,
    ir_recorder_app,
    ir_player_app;

#if defined(EXCLUDE_IR_REMOTE)
static constexpr OldAppCode ir_send_code = LEFT_OUT;
#else
extern app_t ui_ir_remote_main;
static constexpr OldAppCode ir_send_code = built_in<ui_ir_remote_main>();
#endif
constexpr AppDescription ir_send_app = old_app(
    "ir-send", "IR Send",
    "Send infrared remote codes to control a TV or other IR device.",
    AppCategory::IR, &img_ir_remote, ir_send_code);

#if defined(EXCLUDE_IR_RECORDER)
static constexpr OldAppCode ir_recorder_code = LEFT_OUT;
#else
extern app_t ui_ir_recorder_main;
static constexpr OldAppCode ir_recorder_code = built_in<ui_ir_recorder_main>(board_has_sd_storage);
#endif
constexpr AppDescription ir_recorder_app = old_app(
    "ir-recorder", "IR Recorder",
    "Capture an infrared remote's button so you can replay it later.",
    AppCategory::IR, &img_ir_recv, ir_recorder_code);

#if defined(EXCLUDE_IR_PLAYER)
static constexpr OldAppCode ir_player_code = LEFT_OUT;
#else
extern app_t ui_ir_player_main;
static constexpr OldAppCode ir_player_code = built_in<ui_ir_player_main>(board_has_sd_storage);
#endif
constexpr AppDescription ir_player_app = old_app(
    "ir-player", "IR Player",
    "Replay infrared codes you captured earlier.",
    AppCategory::IR, &img_ir_remote, ir_player_code);
