/**
 * @file      factory.ino
 * @author    Lewis He (lewishe@outlook.com)
 * @license   MIT
 * @copyright Copyright (c) 2025  ShenZhen XinYuan Electronic Technology Co., Ltd
 * @date      2025-01-04
 *
 */
#ifdef ARDUINO
#include <LilyGoLog.h>
#include <LilyGoLib.h>
#include <LV_Helper.h>
#include <WiFi.h>
#include <esp_sntp.h>
#include "hal_interface.h"
#include "psram_static.h"
#include "display_speed.h"
#include "lifecycle/boot_marks.h"
#include "memory_wiring.h"
#include "services/memory/memory.h"
#include <WiFi.h>
#include "event_define.h"
#include "web_server.h"
#include "lifecycle/resources/wifi_resource.h"
#if defined(LILYGO_USB_FIDO_HID)
#include "fido2_device.h"
#endif
#if defined(LILYGO_SCREEN_CAPTURE_ENABLED) && LILYGO_SCREEN_CAPTURE_ENABLED
#include "screen_web_server.h"
#endif

extern void setupGui();
#if defined(ARDUINO_T_LORA_PAGER) && !defined(EXCLUDE_WS2812_STRIP)
extern void ui_ws2812_init(void);
#endif

static const char *ntpServer1 = "pool.ntp.org";
static const char *ntpServer2 = "time.nist.gov";
static SemaphoreHandle_t xSemaphore = NULL;

#if defined(USING_BHI260_SENSOR)
static TaskHandle_t bhi260InitTaskHandle = NULL;
#endif

void instanceLockTake()
{
    if (xSemaphore != NULL) {
        if (xSemaphoreTakeRecursive(xSemaphore, portMAX_DELAY) != pdTRUE) {
            LILYGO_LOG_E("Failed to take semaphore");
            assert(0);
        }
    }
}

void instanceLockGive()
{
    if (xSemaphore != NULL) {
        if (xSemaphoreGiveRecursive(xSemaphore) != pdTRUE) {
            LILYGO_LOG_E("Failed to give semaphore");
            assert(0);
        }
    }
}

#if defined(USING_BHI260_SENSOR)
static void deferredBhi260InitTask(void *param)
{
    (void)param;
    LILYGO_LOG_I("Deferred BHI260 init start");

    bool ok = false;
    instanceLockTake();
    if ((instance.getDeviceProbe() & HW_BHI260AP_ONLINE) == 0) {
        ok = instance.initSensor();
    } else {
        ok = true;
    }
    instanceLockGive();

    LILYGO_LOG_I("Deferred BHI260 init %s", ok ? "succeeded" : "failed");
    bhi260InitTaskHandle = NULL;
    vTaskDelete(NULL);
}

static void startDeferredBhi260Init()
{
    if (bhi260InitTaskHandle != NULL) {
        return;
    }

    BaseType_t res = xTaskCreate(deferredBhi260InitTask,
                                 "bhi260/init",
                                 10 * 1024,
                                 NULL,
                                 2,
                                 &bhi260InitTaskHandle);
    if (res != pdPASS) {
        bhi260InitTaskHandle = NULL;
        LILYGO_LOG_E("Failed to create BHI260 init task");
    }
}
#endif

// Callback function (gets called when time adjusts via NTP)
static void time_available(struct timeval *t)
{
    LILYGO_LOG_PRINTLN("Got time adjustment from NTP!");
    // printLocalTime();
    hw_write_rtc_from_system_time();
}

// WARNING: This function is called from a separate FreeRTOS task (thread)!
void WiFiGotIP(arduino_event_t *event)
{
    if (!event || event->event_id != ARDUINO_EVENT_WIFI_STA_GOT_IP) {
        return;
    }

    LILYGO_LOG_PRINTLN("WiFi connected");
    LILYGO_LOG_PRINTLN("IP address: ");
    LILYGO_LOG_PRINTLN(IPAddress(event->event_info.got_ip.ip_info.ip.addr));
    configTime(hw_get_timezone_offset(), hw_get_daylight_offset(), ntpServer1, ntpServer2);
    hw_wifi_remember_connected();
}

void setup()
{
#if defined(LILYGO_DISP_PERF)
    /* What the static initialisers left, before setup() takes anything. */
    const uint32_t perf_boot_free = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    const uint32_t perf_boot_largest = heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL);
    const uint32_t perf_boot_psram_used = heap_caps_get_total_size(MALLOC_CAP_SPIRAM) -
                                          heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
#endif
    boot_mark("start", millis());        /* what the static initialisers left */
    memory_tracking_connect();
    setCpuFrequencyMhz(240);

    /* Keep internal RAM for the radios: see PSRAM_MALLOC_THRESHOLD. */
    heap_caps_malloc_extmem_enable(PSRAM_MALLOC_THRESHOLD);

    Serial.begin(115200);
#if FACTORY_WEB
    web_log_begin();
#endif

    xSemaphore = xSemaphoreCreateRecursiveMutex();
    if (xSemaphore == NULL) {
        LILYGO_LOG_E("Failed to create mutex");
        assert(0);
    }

    sntp_set_time_sync_notification_cb(time_available);

    // Examples of different ways to register wifi events;
    // these handlers will be called from another thread.
    WiFi.onEvent(WiFiGotIP, WiFiEvent_t::ARDUINO_EVENT_WIFI_STA_GOT_IP);
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(false);
    WiFi.disconnect(true);

#if defined(ARDUINO_T_WATCH_S3_ULTRA)
    // Display tuning. TE (tearing-effect) sync makes every QSPI flush wait for
    // the panel's V-blank — up to 20 ms, in LilyGoDispInterface::pushColorsNoDMA.
    // In partial-render mode a full-screen scroll is ~10 flushes, so that wait
    // fires ~10x per frame and collapses scrolling to single-digit fps (it reads
    // as unusable lag with ghosted rows). TE is left OFF so flushes run at SPI
    // speed; partial redraws tear little in practice on this panel. DMA stays off
    // too — its full-screen PSRAM path hangs this panel's init.
    // Must run before begin(), which latches these display params.
    instance.setDisplayParams(/*enableDMA=*/false, /*enableTearingEffect=*/false);
#endif

#if defined(USING_BHI260_SENSOR)
    // Disabling sensor initialization is time-consuming; 
    // sensor initialization will resume after the display is complete.
    LilyGoDeviceInitOptions initOptions = instance.getDefaultInitOptions();
    initOptions.initSensor = false;
    instance.begin(initOptions);
#else
    instance.begin();
#endif
    boot_mark("board", millis());

#if defined(ARDUINO_T_LORA_PAGER) && !defined(EXCLUDE_WS2812_STRIP)
    ui_ws2812_init();
#endif

#if defined(ARDUINO_T_WATCH_S3_ULTRA)
    /* Settings > Display speed: how much internal RAM the draw buffer takes. */
    lvHelperSetInternalDrawRows(display_speed_boot_rows());
#endif
    beginLvglHelper(instance);
#if defined(ARDUINO_T_WATCH_S3_ULTRA)
    display_speed_boot_granted(lvHelperGetInternalDrawRows());
#endif
    boot_mark("display", millis());

    hw_init();
    boot_mark("hardware", millis());

#if defined(LILYGO_USB_FIDO_HID)
    /* Bring up internal-flash credentials and the USB CTAPHID interface before
     * the browser (or the web desktop) can ask for it. */
    fido2_device_begin();
#endif

#if FACTORY_WEB
    web_server_init();
#endif
    boot_mark("services", millis());     /* the security key and the web server's tables */
    setupGui();
    boot_mark("gui", millis());
    wifi_switch_restore();      /* the user's Wi-Fi switch, on unless saved off: rejoins the newest saved network */
    boot_mark("wifi", millis());
#if FACTORY_WEB
#if defined(LILYGO_DISP_PERF)
    web_server_start();         /* perf build: always on, so /api/input can drive scroll tests */
    web_server_set_pairing(true);   /* prints the PIN on serial */
#else
    if (web_server_enabled()) web_server_start();     /* Settings > Web desktop */
#endif
#elif defined(LILYGO_SCREEN_CAPTURE_ENABLED) && LILYGO_SCREEN_CAPTURE_ENABLED
    screen_web_server_setup();
#endif

#if defined(USING_BHI260_SENSOR)
    startDeferredBhi260Init();
#endif
    boot_mark("ready", millis());        /* web desktop started if it is switched on */
    boot_marks_log();

#if defined(LILYGO_DISP_PERF)
    {
        extern uint8_t ui_active_style;
        Serial.printf("[PERF] ui_active_style=%u (0=Classic 1=Vivid 2=Deep 3=Expressive)\n",
                      (unsigned)ui_active_style);
        Serial.printf("[PERF] boot: internal free=%u largest=%u, psram used=%u, psram statics in internal=%u\n",
                      (unsigned)perf_boot_free, (unsigned)perf_boot_largest, (unsigned)perf_boot_psram_used,
                      (unsigned)psram_static_fallback_bytes());
        Serial.printf("[PERF] setup done: internal free=%u largest=%u\n",
                      (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                      (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL));
        extern void perf_sampler_begin(void);
        perf_sampler_begin();
    }
#endif

    LILYGO_LOG_PRINTLN("Start done. run main loop");
    hw_ui_watchdog_start();
}

void loop()
{
    hw_ui_watchdog_feed();
#if defined(LILYGO_DISP_PERF)
    static uint64_t perf_hw_us, perf_lv_us, perf_poll_us, perf_last;
    static uint32_t perf_loops;
    uint64_t perf_t0 = esp_timer_get_time();
#endif
    instanceLockTake();
#if defined(LILYGO_DISP_PERF)
    static uint64_t perf_lock_us, perf_board_us;
    uint64_t perf_ta = esp_timer_get_time();
#endif
    instance.loop();
#if defined(LILYGO_DISP_PERF)
    uint64_t perf_tb = esp_timer_get_time();
    perf_lock_us += perf_ta - perf_t0;
    perf_board_us += perf_tb - perf_ta;
#endif
#if defined(USING_ST25R3916)
    hw_loop_nfc();
#endif
#if defined(LILYGO_DISP_PERF)
    uint64_t perf_t1 = esp_timer_get_time();
#endif
    uint32_t idle_ms = lv_timer_handler();
#if defined(LILYGO_DISP_PERF)
    uint64_t perf_t2 = esp_timer_get_time();
#endif
    hw_wifi_poll();
    wifi_station_keep(millis());
    hw_steps_poll();
    memory_tracking::poll(millis());
    instanceLockGive();
#if defined(LILYGO_DISP_PERF)
    /* Where a second of loop() goes: board + NFC, LVGL, Wi-Fi + steps polls. */
    uint64_t perf_t3 = esp_timer_get_time();
    perf_hw_us += perf_t1 - perf_t0;
    perf_lv_us += perf_t2 - perf_t1;
    perf_poll_us += perf_t3 - perf_t2;
    perf_loops++;
    if (perf_t3 - perf_last >= 1000000) {
        if (perf_lv_us > 100000) {      /* only while the UI is busy */
            Serial.printf("[PERF] loop: n=%u hw=%llums (lock=%llums board=%llums) lvgl=%llums polls=%llums\n",
                          (unsigned)perf_loops, perf_hw_us / 1000, perf_lock_us / 1000, perf_board_us / 1000,
                          perf_lv_us / 1000, perf_poll_us / 1000);
        }
        perf_hw_us = perf_lv_us = perf_poll_us = perf_lock_us = perf_board_us = 0;
        perf_loops = 0;
        perf_last = perf_t3;
    }
    extern void disp_perf_dump(void);
    disp_perf_dump();
    extern void perf_sampler_poll(void);
    perf_sampler_poll();
#endif
    // Sleep only until the next LVGL timer is due (1..5 ms): keeps frame and
    // input pacing tight while animating, still yields to other tasks.
    delay(idle_ms < 1 ? 1 : (idle_ms > 5 ? 5 : idle_ms));
}

#endif
