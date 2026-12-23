/**
 * @file      BHI260AP_KlioRepCounter.ino
 * @license   MIT
 * @brief     Stage 0 sensor test for the self-taught repetition counter.
 *
 * LilyGoLib already boots the BHI260AP with the Bosch Klio (self-learning)
 * firmware, so this sketch only drives the Klio algorithm:
 *
 *   1. Learning: repeat one movement until the progress reaches 100 %.
 *   2. Counting: the learned pattern is recognized and its repetitions are
 *      counted live. A set ends after SET_IDLE_TIMEOUT_MS without a new
 *      repetition; the watch vibrates and the set is added to the history line.
 *
 * The learned pattern is stored on the SD card (PATTERN_FILE) and loaded at the
 * next boot, because the sensor firmware runs from RAM and forgets it.
 *
 * Pass criterion for stage 0: the movement is learned in under a minute, and
 * 4 of 5 sets of 10 repetitions are counted as 9, 10 or 11.
 *
 * Everything is also logged to Serial (115200) with the raw sensor values.
 */
#include <LilyGoLib.h>
#include <LV_Helper.h>

#ifdef USING_BHI260_SENSOR

#include <SD.h>
#include "RepSetTracker.h"

static const float KLIO_SAMPLE_RATE_HZ = 25.0f;
static const uint32_t SET_IDLE_TIMEOUT_MS = 3000;
static const uint8_t PATTERN_SLOT = 0;
static const uint16_t PATTERN_MAX_BYTES = 252;
static const char *PATTERN_DIR = "/klio";
static const char *PATTERN_FILE = "/klio/pattern0.bin";
static const size_t SET_HISTORY_LENGTH = 5;

// A Bosch forum report says recognition only works while learning is enabled too.
// Set to false to test recognition alone.
static const bool KEEP_LEARNING_ENABLED_WHILE_COUNTING = true;

enum class Mode {
    Learning,
    Counting,
};

static SensorBHI260AP_Klio klio(instance.sensor);
static RepSetTracker sets(SET_IDLE_TIMEOUT_MS);

static Mode mode = Mode::Learning;
static bool screen_dirty = true;

// Written by the Klio callbacks, consumed by loop().
static uint8_t learning_progress = 0;
static SensorBHI260AP_Klio::LearningChangeReason learning_reason = SensorBHI260AP_Klio::LEARNING_PROGRESSING;
static uint32_t learning_movement_started_ms = 0;
static bool learned_pattern_ready = false;

static uint16_t reported_sets = 0;
static int set_history[SET_HISTORY_LENGTH];
static size_t set_history_count = 0;

static lv_obj_t *status_label;
static lv_obj_t *count_label;
static lv_obj_t *detail_label;
static lv_obj_t *history_label;

/*
 * Pattern storage on the SD card
 */

static bool savePattern(const uint8_t *pattern, uint16_t size)
{
    if (!(instance.getDeviceProbe() & HW_SD_ONLINE)) {
        return false;
    }
    instance.lockSPI();
    SD.mkdir(PATTERN_DIR);
    File file = SD.open(PATTERN_FILE, FILE_WRITE);
    size_t written = 0;
    if (file) {
        written = file.write(pattern, size);
        file.close();
    }
    instance.unlockSPI();
    return written == size;
}

// Returns the pattern size, or 0 when no stored pattern is available.
static uint16_t loadPattern(uint8_t *pattern, uint16_t capacity)
{
    if (!(instance.getDeviceProbe() & HW_SD_ONLINE)) {
        return 0;
    }
    instance.lockSPI();
    size_t size = 0;
    File file = SD.open(PATTERN_FILE, FILE_READ);
    if (file) {
        if (file.size() <= capacity) {
            size = file.read(pattern, capacity);
        }
        file.close();
    }
    instance.unlockSPI();
    return (uint16_t)size;
}

/*
 * Klio control
 */

static void startLearning()
{
    mode = Mode::Learning;
    learning_progress = 0;
    learning_reason = SensorBHI260AP_Klio::LEARNING_PROGRESSING;
    learning_movement_started_ms = 0;
    learned_pattern_ready = false;
    screen_dirty = true;

    // learning() makes the driver deliver learning events; the reset drops any
    // half-learned movement so the progress starts from zero.
    bool ok = klio.learning() && klio.setState(true, true, true, true);
    Serial.printf("[klio] learning started: %s\n", ok ? "ok" : klio.errorToString());
}

static bool startCounting(const uint8_t *pattern, uint16_t size)
{
    uint8_t slot = PATTERN_SLOT;
    if (!klio.writePattern(slot, pattern, size) || !klio.recognition(&slot, 1)) {
        Serial.printf("[klio] pattern rejected: %s\n", klio.errorToString());
        return false;
    }
    if (KEEP_LEARNING_ENABLED_WHILE_COUNTING) {
        klio.learning();
    }
    sets.discardCurrentSet();
    mode = Mode::Counting;
    screen_dirty = true;
    Serial.printf("[klio] counting pattern in slot %u (%u bytes)\n", slot, size);
    return true;
}

static void adoptLearnedPattern()
{
    uint8_t pattern[PATTERN_MAX_BYTES];
    uint16_t size = sizeof(pattern);
    if (!klio.getLearnPattern(pattern, &size)) {
        Serial.printf("[klio] reading the learned pattern failed: %s\n", klio.errorToString());
        startLearning();
        return;
    }
    Serial.printf("[klio] learned %u bytes after %.1f s of movement\n",
                  size, (millis() - learning_movement_started_ms) / 1000.0f);
    Serial.printf("[klio] pattern stored on SD: %s\n", savePattern(pattern, size) ? "yes" : "no");
    if (startCounting(pattern, size)) {
        instance.vibrator();
    } else {
        startLearning();
    }
}

static void onLearningEvent(SensorBHI260AP_Klio::LearningChangeReason reason, uint32_t progress,
                            int learn_index, void *user_data)
{
    if (mode != Mode::Learning) {
        return;
    }
    if (progress != learning_progress || reason != learning_reason) {
        Serial.printf("[klio] learning progress=%lu reason=%d index=%d\n",
                      (unsigned long)progress, (int)reason, learn_index);
        screen_dirty = true;
    }
    if (progress == 0) {
        learning_movement_started_ms = 0;
    } else if (learning_movement_started_ms == 0) {
        learning_movement_started_ms = millis();
    }
    learning_progress = progress;
    learning_reason = reason;
    if (learn_index != SensorBHI260AP_Klio::INVALID_LEARNING_INDEX) {
        // Reading the pattern talks to the sensor, so it waits until the FIFO is parsed.
        learned_pattern_ready = true;
    }
}

static void onRecognitionEvent(uint8_t pattern_id, float count, void *user_data)
{
    if (mode != Mode::Counting) {
        return;
    }
    float before = sets.count();
    sets.onSensorCount(count, millis());
    if (sets.count() != before) {
        Serial.printf("[klio] t=%lu pattern=%u sensor_count=%.2f set_count=%.2f\n",
                      (unsigned long)millis(), pattern_id, count, sets.count());
        screen_dirty = true;
    }
}

static void printKlioInfo()
{
    uint8_t value[PATTERN_MAX_BYTES];
    uint16_t size = sizeof(value);
    if (klio.getParameter(KLIO_PARAM_ALGORITHM_VERSION, value, &size) && size > 0) {
        value[size < sizeof(value) ? size : sizeof(value) - 1] = '\0';
        Serial.printf("[klio] algorithm version: %s\n", (const char *)value);
    }
    size = sizeof(value);
    if (klio.getParameter(KLIO_PARAM_PATTERN_BLOB_SIZE, value, &size) && size >= sizeof(uint16_t)) {
        uint16_t blob_size;
        memcpy(&blob_size, value, sizeof(blob_size));
        Serial.printf("[klio] pattern size: %u bytes\n", blob_size);
    }
    Serial.printf("[klio] pattern slots: %u\n", klio.getMaxPatterns());
}

/*
 * Screen
 */

static void reportFinishedSets()
{
    if (sets.finishedSets() == reported_sets) {
        return;
    }
    reported_sets = sets.finishedSets();
    int reps = RepSetTracker::wholeReps(sets.lastSetCount());
    Serial.printf("[klio] SET %u: %d reps (%.2f)\n", reported_sets, reps, sets.lastSetCount());

    if (set_history_count == SET_HISTORY_LENGTH) {
        memmove(set_history, set_history + 1, sizeof(set_history) - sizeof(set_history[0]));
        set_history_count--;
    }
    set_history[set_history_count++] = reps;
    instance.vibrator();
    screen_dirty = true;
}

static const char *learningHint()
{
    switch (learning_reason) {
    case SensorBHI260AP_Klio::LEARNING_NO_REPETITIVE_ACTIVITY:
        return "Not repetitive, start again";
    case SensorBHI260AP_Klio::LEARNING_NO_SIGNIFICANT:
        return "Movement too small";
    default:
        return "Repeat the movement";
    }
}

static void refreshScreen()
{
    if (!screen_dirty) {
        return;
    }
    screen_dirty = false;

    if (mode == Mode::Learning) {
        lv_label_set_text(status_label, "Learning");
        lv_label_set_text_fmt(count_label, "%u%%", learning_progress);
        lv_label_set_text(detail_label, learningHint());
    } else {
        lv_label_set_text(status_label, "Counting");
        lv_label_set_text_fmt(count_label, "%d", RepSetTracker::wholeReps(sets.count()));
        lv_label_set_text_fmt(detail_label, "raw %.2f", sets.count());
    }

    char history[64] = "Sets:";
    size_t used = strlen(history);
    for (size_t i = 0; i < set_history_count && used < sizeof(history); i++) {
        used += snprintf(history + used, sizeof(history) - used, " %d", set_history[i]);
    }
    lv_label_set_text(history_label, set_history_count ? history : "Sets: none yet");
}

static lv_obj_t *createButton(const char *text, lv_align_t align, int32_t x_offset, lv_event_cb_t on_click)
{
    lv_obj_t *button = lv_button_create(lv_screen_active());
    lv_obj_set_size(button, 180, 70);
    lv_obj_align(button, align, x_offset, -20);
    lv_obj_add_event_cb(button, on_click, LV_EVENT_CLICKED, NULL);
    lv_obj_t *label = lv_label_create(button);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_24, 0);
    lv_label_set_text(label, text);
    lv_obj_center(label);
    return button;
}

static void createScreen()
{
    lv_obj_t *screen = lv_screen_active();

    status_label = lv_label_create(screen);
    lv_obj_set_style_text_font(status_label, &lv_font_montserrat_28, 0);
    lv_obj_align(status_label, LV_ALIGN_TOP_MID, 0, 30);

    count_label = lv_label_create(screen);
    lv_obj_set_style_text_font(count_label, &lv_font_montserrat_48, 0);
    lv_obj_align(count_label, LV_ALIGN_CENTER, 0, -70);

    detail_label = lv_label_create(screen);
    lv_obj_set_style_text_font(detail_label, &lv_font_montserrat_20, 0);
    lv_obj_align(detail_label, LV_ALIGN_CENTER, 0, -15);

    history_label = lv_label_create(screen);
    lv_obj_set_style_text_font(history_label, &lv_font_montserrat_24, 0);
    lv_obj_align(history_label, LV_ALIGN_CENTER, 0, 35);

    createButton("Learn", LV_ALIGN_BOTTOM_LEFT, 50, [](lv_event_t *e) {
        startLearning();
    });
    createButton("Zero", LV_ALIGN_BOTTOM_RIGHT, -50, [](lv_event_t *e) {
        sets.discardCurrentSet();
        screen_dirty = true;
    });
}

static void haltWithMessage(const char *message)
{
    Serial.println(message);
    lv_obj_t *label = lv_label_create(lv_screen_active());
    lv_obj_set_style_text_font(label, &lv_font_montserrat_24, 0);
    lv_label_set_text(label, message);
    lv_obj_center(label);
    while (1) {
        lv_task_handler();
        delay(5);
    }
}

void setup()
{
    Serial.begin(115200);

    instance.begin();
    beginLvglHelper(instance);
    instance.setBrightness(DEVICE_MAX_BRIGHTNESS_LEVEL);

    if (!(instance.getDeviceProbe() & HW_BHI260AP_ONLINE)) {
        haltWithMessage("Sensor is not online");
    }
    if (!klio.begin()) {
        haltWithMessage("Sensor firmware has no Klio");
    }
    printKlioInfo();

    klio.setLearningCallback(onLearningEvent, nullptr);
    klio.setRecognitionCallback(onRecognitionEvent, nullptr);

    createScreen();

    uint8_t pattern[PATTERN_MAX_BYTES];
    uint16_t size = loadPattern(pattern, sizeof(pattern));
    Serial.printf("[klio] stored pattern: %u bytes\n", size);
    if (size == 0 || !startCounting(pattern, size)) {
        startLearning();
    }

    if (!klio.enable(KLIO_SAMPLE_RATE_HZ, 0)) {
        haltWithMessage("Klio sensor did not start");
    }
}

void loop()
{
    // Reads the sensor FIFO, which runs the Klio callbacks above.
    instance.loop();

    if (learned_pattern_ready) {
        learned_pattern_ready = false;
        adoptLearnedPattern();
    }
    if (mode == Mode::Counting) {
        sets.onTick(millis());
        reportFinishedSets();
    }
    refreshScreen();

    lv_task_handler();
    delay(5);
}

#else

void setup()
{
    Serial.begin(115200);
}

void loop()
{
    Serial.println("This example only supports boards with the BHI260AP sensor.");
    delay(1000);
}

#endif
