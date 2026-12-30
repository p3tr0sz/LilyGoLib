/**
 * @file  display_test_app.cpp
 * @brief Pictures that show whether the display is all right: full colours, bars, grey steps, a grid, a chessboard.
 *
 * domain/ has the pictures, ui/ the two screens: one for a watch that is touched, one with buttons for the other boards. The
 * display stays lit while the app is open.
 */
#include "core/app/app_code.h"
#include "services/board/board.h"
#include "ui/create_screen.h"

#include <lvgl.h>

extern const AppDescription display_test_app;

static AppInstance create(const AppContext &context)
{
#if FACTORY_WATCH_UI
    return display_test::create_caption_screen(context.closer);
#else
    return display_test::create_panel_screen(context.closer);
#endif
}

LV_IMG_DECLARE(img_test);
static constexpr AppCode CODE = in_this_build(create, &img_test);

constexpr AppDescription display_test_app = {
    "display-test", "Display Test",
    "Test the screen: full colours, colour bars, grey steps and grids.",
    AppCategory::Hardware, CODE.icon, CODE.create, AppFrame::WholeScreen, CODE.is_available,
};
