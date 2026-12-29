/**
 * @file      main.cpp
 * @author    Lewis He (lewishe@outlook.com)
 * @license   MIT
 * @copyright Copyright (c) 2025  ShenZhen XinYuan Electronic Technology Co., Ltd
 * @date      2025-01-08
 *
 */

#ifndef ARDUINO
#include <LilyGoLog.h>
#include <stdio.h>
#include "lvgl.h"
#include <unistd.h>
#define SDL_MAIN_HANDLED        /*To fix SDL's "undefined reference to WinMain" issue*/
#include <SDL2/SDL.h>
#include "drivers/sdl/lv_sdl_mouse.h"
#include "drivers/sdl/lv_sdl_mousewheel.h"
#include "drivers/sdl/lv_sdl_keyboard.h"
#include "demos/lv_demos.h"
#include "examples/lv_examples.h"

#include "hal_interface.h"
#include "core/lifecycle/boot_marks.h"
#include "wiring/app_host_wiring.h"
#include "wiring/memory_wiring.h"
#include "services/board/board_lock.h"
#include "services/memory/memory.h"
#include "services/steps/steps.h"
#include "services/storage/storage.h"
#include "services/wifi/wifi_resource.h"
#if FACTORY_WEB
#include "web_server.h"

/* Simulator stand-in for the SD card slot: F3 inserts or removes the card. */
static int sdl_sd_key_watch(void *userdata, SDL_Event *event)
{
    LV_UNUSED(userdata);
    if (event->type == SDL_KEYDOWN && event->key.keysym.sym == SDLK_F3 && !event->key.repeat) {
        simulated_card().is_in = !simulated_card().is_in;
        printf("simulator: SD card %s\n", simulated_card().is_in ? "put in" : "taken out");
    }
    return 1;
}
#endif

extern void setupGui();
extern void hw_init();

static lv_display_t *lvDisplay;
static lv_indev_t *lvMouse;
static lv_indev_t *lvMouseWheel;
static lv_indev_t *lvKeyboard;


#if FACTORY_WATCH_UI
extern "C" void lilygo_power_menu_request(void);

/* Simulator stand-in for holding the PWR button: F2 opens the power menu. */
static int sdl_power_key_watch(void *userdata, SDL_Event *event)
{
    LV_UNUSED(userdata);
    if (event->type == SDL_KEYDOWN && event->key.keysym.sym == SDLK_F2 && !event->key.repeat) {
        lilygo_power_menu_request();
    }
    return 1;
}
#endif


void hal_setup(void)
{
    // Workaround for sdl2 `-m32` crash
    // https://bugs.launchpad.net/ubuntu/+source/libsdl2/+bug/1775067/comments/7
#ifndef WIN32
    setenv("DBUS_FATAL_WARNINGS", "0", 1);
#endif

    /* Add a display
     * Use the 'monitor' driver which creates window on PC's monitor to simulate a display*/


    lvDisplay = lv_sdl_window_create(SDL_HOR_RES, SDL_VER_RES);
    lvMouse = lv_sdl_mouse_create();
    lvMouseWheel = lv_sdl_mousewheel_create();
    lvKeyboard = lv_sdl_keyboard_create();
#if FACTORY_WATCH_UI
    SDL_AddEventWatch(sdl_power_key_watch, NULL);
#endif
}

void hal_loop(void)
{
    Uint32 lastTick = SDL_GetTicks();
    while (1) {
        fflush(stdout);
        SDL_Delay(5);
        Uint32 current = SDL_GetTicks();
        lv_tick_inc(current - lastTick); // Update the tick timer. Tick is new for LVGL 9
        lastTick = current;
        board_lock_take();      // as in the watch's loop()
        app_host_pass_buttons_on();
        lv_timer_handler(); // Update the UI-
        wifi_retry(current);
        step_counter().poll();
        card_storage().poll();
        memory_tracking::poll(current);
        board_lock_give();
    }
}


extern "C" int main(void)
{
    memory_tracking_connect();
#if FACTORY_WEB
    web_log_begin();
#endif
    lv_init();

    hal_setup();
    LILYGO_LOG_PRINTF("hello lvgl\n");
    boot_mark("display", SDL_GetTicks());   /* the same steps as the watch's setup() */
    //****************** */
    hw_init();
    boot_mark("hardware", SDL_GetTicks());
#if FACTORY_WEB
    web_server_init();
#endif
    boot_mark("services", SDL_GetTicks());
    setupGui();
    boot_mark("gui", SDL_GetTicks());
    wifi_switch_restore();      /* as on the watch; the simulator's Wi-Fi parts only start and stop */
    boot_mark("wifi", SDL_GetTicks());
#if FACTORY_WEB
    SDL_AddEventWatch(sdl_sd_key_watch, NULL);
    if (web_server_enabled()) web_server_start();     /* on by default in the simulator */
#endif
    boot_mark("ready", SDL_GetTicks());
    boot_marks_log();


    //****************** */
    hal_loop();
}
#endif
