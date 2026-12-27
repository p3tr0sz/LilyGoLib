#include "lap_list.h"

#include "apps/stopwatch/domain/lap_text.h"
#include "ui_kit/cards.h"
#include "ui_kit/made.h"
#include "ui_kit/try_build.h"

namespace stopwatch {

/* All 30 fit into the room the shell asks for before it opens an app: with them the page takes 47 KB in the simulator. */
void LapList::build(lv_obj_t *page, const LapStopwatch &stopwatch)
{
    card_ = ui_made(ui_create_card(page, nullptr));
    lv_obj_set_flex_flow(card_, LV_FLEX_FLOW_COLUMN_REVERSE);       /* the row added last is the top one */
    clear();
    for (size_t lap = 0; lap < stopwatch.lap_count(); lap++) add_row(stopwatch, lap);
}

/* The room for the row is asked for first, so no lap is taken that could not be shown. */
void LapList::take_lap(LapStopwatch &stopwatch)
{
    ui_try_build(card_, [&](lv_obj_t *) {
        if (stopwatch.lap() == LapResult::Added) add_row(stopwatch, stopwatch.lap_count() - 1);
    });
}

void LapList::clear()
{
    lv_obj_clean(card_);
    lv_obj_add_flag(card_, LV_OBJ_FLAG_HIDDEN);
}

void LapList::add_row(const LapStopwatch &stopwatch, size_t lap)
{
    const uint64_t began_ms = lap ? stopwatch.elapsed_at_lap_ms(lap - 1) : 0;
    char title[12];
    lv_snprintf(title, sizeof(title), "Lap %u", static_cast<unsigned>(lap + 1));
    LapText time;
    write_lap_time(stopwatch.elapsed_at_lap_ms(lap) - began_ms, time);
    ui_made(ui_create_card_info(card_, nullptr, title, time));
    lv_obj_remove_flag(card_, LV_OBJ_FLAG_HIDDEN);
}

}   // namespace stopwatch
