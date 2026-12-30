/**
 * @file  media_apps.cpp
 * @brief Audio apps and the game that are not rewritten yet (old_app.h).
 */
#include "old_app.h"

#include "services/board/board.h"

LV_IMG_DECLARE(img_music);
LV_IMG_DECLARE(img_network_radio);
LV_IMG_DECLARE(img_microphone);
LV_IMG_DECLARE(img_mic);
LV_IMG_DECLARE(img_face);
LV_IMG_DECLARE(img_game);

/* core/lifecycle/watch_parts.h and services/: what the app holds while it is open. */
extern const app_resource_t *const listening_app_resources[];
extern const app_resource_t *const recording_app_resources[];
extern const app_resource_t *const speaker_app_resources[];
extern const app_resource_t *const net_radio_app_resources[];

extern const AppDescription player_app,
    net_radio_app,
    recorder_app,
    microphone_app,
    i2s_test_app,
    music_eyes_app,
    nes_app;

#if defined(EXCLUDE_AUDIO_PLAYER)
static constexpr OldAppCode player_code = LEFT_OUT;
#else
extern app_t ui_music_player_main;
static constexpr OldAppCode player_code = built_in<ui_music_player_main>(nullptr, speaker_app_resources);
#endif
constexpr AppDescription player_app = old_app(
    "player", "Player",
    "Play audio files stored on the watch.",
    AppCategory::Media, &img_music, player_code);

#if defined(EXCLUDE_AUDIO_PLAYER)
static constexpr OldAppCode net_radio_code = LEFT_OUT;
#else
extern app_t ui_net_radio_main;
static constexpr OldAppCode net_radio_code = built_in<ui_net_radio_main>(nullptr, net_radio_app_resources);
#endif
constexpr AppDescription net_radio_app = old_app(
    "net-radio", "Net Radio",
    "Stream internet radio stations over Wi-Fi.",
    AppCategory::Media, &img_network_radio, net_radio_code);

#if defined(EXCLUDE_AUDIO_RECORDER)
static constexpr OldAppCode recorder_code = LEFT_OUT;
#else
extern app_t ui_recorder_main;
static constexpr OldAppCode recorder_code = built_in<ui_recorder_main>(nullptr, recording_app_resources);
#endif
constexpr AppDescription recorder_app = old_app(
    "recorder", "Recorder",
    "Record up to five seconds with the microphone and play them back.",
    AppCategory::Media, &img_microphone, recorder_code);

#if defined(EXCLUDE_MICROPHONE)
static constexpr OldAppCode microphone_code = LEFT_OUT;
#else
extern app_t ui_microphone_main;
static constexpr OldAppCode microphone_code = built_in<ui_microphone_main>(nullptr, listening_app_resources);
#endif
constexpr AppDescription microphone_app = old_app(
    "microphone", "Mic",
    "Live microphone level and waveform.",
    AppCategory::Media, &img_mic, microphone_code);

#if defined(EXCLUDE_AUDIO_PLAYER) || defined(EXCLUDE_I2S_TEST)
static constexpr OldAppCode i2s_test_code = LEFT_OUT;
#else
extern app_t ui_i2s_test_main;
static constexpr OldAppCode i2s_test_code = built_in<ui_i2s_test_main>(nullptr, speaker_app_resources);
#endif
constexpr AppDescription i2s_test_app = old_app(
    "i2s-test", "I2S Test",
    "Test the I2S audio output with tone playback.",
    AppCategory::Hardware, &img_music, i2s_test_code);

extern app_t ui_music_eyes_main;
static constexpr OldAppCode music_eyes_code = built_in<ui_music_eyes_main>(nullptr, listening_app_resources);
constexpr AppDescription music_eyes_app = old_app(
    "music-eyes", "Music Eyes",
    "An audio-reactive animated display.",
    AppCategory::Media, &img_face, music_eyes_code);

#if defined(EXCLUDE_NES) || !(defined(ARDUINO_T_DECK_V2) || defined(ARDUINO_T_LORA_PAGER))
static constexpr OldAppCode nes_code = LEFT_OUT;
#else
extern app_t ui_nes_main;
static constexpr OldAppCode nes_code = built_in<ui_nes_main>(nullptr, speaker_app_resources);
#endif
constexpr AppDescription nes_app = old_app(
    "nes", "NES",
    "Play .nes games from the SD card.",
    AppCategory::Media, &img_game, nes_code);
