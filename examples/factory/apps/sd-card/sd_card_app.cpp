/**
 * @file  sd_card_app.cpp
 * @brief Whether an SD card is in and mounted, how large and how full it is, and a test of its speed. It is services/storage/ that
 *        mounts and measures; this is its page.
 */
#include "application/card_work.h"
#include "core/app/app_code.h"
#include "services/board/board.h"
#include "ui/create_screen.h"

#include <lvgl.h>

extern const AppDescription sd_card_app;

#if defined(EXCLUDE_SD_APPS)

static constexpr AppCode CODE = LEFT_OUT;

#else

static AppInstance create(const AppContext &context)
{
    return sd_card::create_screen(card_storage(), milliseconds_since_start, context.memory);
}

LV_IMG_DECLARE(img_sdcard);
static constexpr AppCode CODE = in_this_build(create, &img_sdcard, board_has_sd_storage);

#endif

static constexpr auto BUFFERS = declared_buffers(sd_card::TEST_BLOCK);

constexpr AppDescription sd_card_app = {
    "sd-card", "SD Card",
    "SD card status: capacity, free space and mount state.",
    AppCategory::Storage, CODE.icon, CODE.create, AppFrame::TitledPage, CODE.is_available, nullptr,
    BUFFERS.data(), BUFFERS.size(),
};
