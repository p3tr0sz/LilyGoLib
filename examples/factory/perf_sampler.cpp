/**
 * @file      perf_sampler.cpp
 * @brief     Sampling profiler for the UI task, perf builds only (-D LILYGO_DISP_PERF).
 *
 * A hardware timer interrupts the loop task's core 2000 times a second and
 * records the call stack the loop task was interrupted in. Send 'p' on the
 * serial port to start a run; when the buffer is full each sample is printed
 * as a "[PROF] <pc> <caller> <caller's caller> ..." line, to be resolved with
 * addr2line against firmware.elf. Not compiled into normal builds.
 *
 * Other serial commands: '0'..'3' save that Display speed (by its saved value:
 * 0 Fast, 1 Balanced, 2 Save memory, 3 Extra fast) and restart;
 * "r<rows><newline>" restarts with a draw buffer of that many rows; 'b' swipes
 * back out of the open app (the Bluetooth apps pause Wi-Fi, so the web API
 * cannot reach the watch while one is open).
 */
#if defined(ARDUINO) && defined(LILYGO_DISP_PERF)
#include <Arduino.h>
#include <lvgl.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/xtensa_context.h>
#include <esp_debug_helpers.h>
#include <xtensa/hal.h>
#include "display_speed.h"
#include "hal_interface.h"

#if FACTORY_WEB
void web_screen_perf_swipe(int16_t x, int16_t y, int16_t x2, int16_t y2);    /* web_screen.cpp */
#endif

#define PERF_SAMPLES    600
#define PERF_DEPTH      16
#define PERF_PERIOD_US  1000

static uint32_t (*s_pc)[PERF_DEPTH];      /* in PSRAM: 38 KB of internal RAM would starve the radios */
static volatile uint32_t s_count = PERF_SAMPLES;    /* full = idle */
static volatile bool s_dump = false;
static TaskHandle_t s_ui_task;
static hw_timer_t *s_timer;

static void IRAM_ATTR perf_sample_isr(void)
{
    if (s_count >= PERF_SAMPLES) return;
    TaskHandle_t cur = xTaskGetCurrentTaskHandleForCPU(xPortGetCoreID());
    if (cur != s_ui_task) return;
    /* The interrupted context sits on the task's stack; the TCB's first
     * field (pxTopOfStack) points at it while the interrupt runs. */
    XtExcFrame *frame = *(XtExcFrame **)cur;
    xthal_window_spill();           /* callers' frames onto the stack, so they can be walked */
    esp_backtrace_frame_t bt = { (uint32_t)frame->pc, (uint32_t)frame->a1, (uint32_t)frame->a0, NULL };
    uint32_t *row = s_pc[s_count];
    int depth = 0;
    row[depth++] = bt.pc;
    while (depth < PERF_DEPTH && bt.next_pc != 0 && esp_backtrace_get_next_frame(&bt)) {
        row[depth++] = bt.pc;
    }
    if (depth < PERF_DEPTH) row[depth] = 0;
    if (++s_count >= PERF_SAMPLES) s_dump = true;
}

/* Call from setup(), on the loop task. */
void perf_sampler_begin(void)
{
    s_pc = (uint32_t (*)[PERF_DEPTH])ps_malloc(sizeof(uint32_t) * PERF_SAMPLES * PERF_DEPTH);
    if (!s_pc) return;
    s_ui_task = xTaskGetCurrentTaskHandle();
    s_timer = timerBegin(3, 80, true);              /* 1 MHz tick */
    timerAttachInterrupt(s_timer, perf_sample_isr, true);
    timerAlarmWrite(s_timer, PERF_PERIOD_US, true);
    timerAlarmEnable(s_timer);
}

/* Call from loop(). */
void perf_sampler_poll(void)
{
    /* A measuring build stays awake: asleep, the watch can't be flashed or reached. */
    lv_display_trigger_activity(NULL);
    static bool rows_pending = false;   /* after 'r': digits are a draw-buffer row count */
    static uint32_t rows_value = 0;
    while (Serial.available()) {
        int c = Serial.read();
        if (rows_pending) {
            if (c >= '0' && c <= '9') {
                rows_value = rows_value * 10 + (uint32_t)(c - '0');
                continue;
            }
            rows_pending = false;
            if (rows_value >= 2 && rows_value <= 502) {
                /* "r68<newline>": boot with a 68-row draw buffer, to compare strip heights. */
                display_speed_perf_save_rows((uint16_t)rows_value);
                Serial.printf("[PERF] draw buffer rows %u, restarting\n", (unsigned)rows_value);
                delay(200);
                ESP.restart();
            }
            continue;
        }
        if (c == 'r') {
            rows_pending = true;
            rows_value = 0;
        } else if (c == 'p' && s_pc) {
            s_dump = false;
            s_count = 0;
            Serial.println("[PROF] start");
#if FACTORY_WEB
        } else if (c == 'b') {
            web_screen_perf_swipe(20, 250, 380, 250);
            Serial.println("[PERF] back swipe");
#endif
        } else if (c >= '0' && c < '0' + DISPLAY_SPEED_COUNT) {
            /* '0'..'3': save the Display speed with that saved value and restart, to compare them. */
            display_speed_save((display_speed_t)(c - '0'));
            Serial.printf("[PERF] display speed %c, restarting\n", c);
            delay(200);
            ESP.restart();
        }
    }
    if (!s_dump) return;
    s_dump = false;
    for (uint32_t i = 0; i < PERF_SAMPLES; i++) {
        Serial.print("[PROF]");
        for (uint32_t j = 0; j < PERF_DEPTH && s_pc[i][j]; j++) Serial.printf(" %08x", (unsigned)s_pc[i][j]);
        Serial.println();
    }
    Serial.println("[PROF] end");
}
#endif
