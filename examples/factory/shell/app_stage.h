/**
 * @file  app_stage.h
 * @brief What the watch does around an app that opens or closes: radios, haptics, the crash note, the
 *        tile it is shown on. AppHost decides when; an implementation knows how.
 */
#pragma once

#include "core/app/app_description.h"

class AppStage {
public:
    /* The empty tile an app is built on; nullptr while the screen is locked. */
    virtual lv_obj_t *area() = 0;

    virtual bool take_resources(const AppDescription &app) = 0;     /* false: the person was told why */
    virtual void before_build(const AppDescription &app) = 0;
    virtual void show_app() = 0;

    virtual void give_back_resources() = 0;
    virtual void show_launcher() = 0;

    /* The app threw. First the tile is emptied; once the launcher is back, the person is told. */
    virtual void clear_area() = 0;
    virtual void say_app_stopped(const AppDescription &app) = 0;

protected:
    ~AppStage() = default;
};
