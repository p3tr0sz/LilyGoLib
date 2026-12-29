#include "test_card.h"

#include "apps/sd-card/domain/number_text.h"
#include "ui_kit/cards.h"
#include "ui_kit/labels.h"
#include "ui_kit/made.h"

namespace sd_card {

static constexpr char STOP[] = "Stop";

static const char *text_of(TestStatus status)
{
    switch (status) {
    case TestStatus::NotRun:        return "Not run";
    case TestStatus::Running:       return "Testing...";
    case TestStatus::Stopped:       return "Stopped";
    case TestStatus::Done:          return "Done";
    case TestStatus::NoFile:        return "No test file";
    case TestStatus::CardFull:      return "Card is full";
    case TestStatus::WriteFailed:   return "Write failed";
    case TestStatus::ReadFailed:    return "Read failed";
    }
    return "";
}

static void show_rate(lv_obj_t *row, const std::optional<uint32_t> &bytes_per_second, bool may_still_come)
{
    if (bytes_per_second) show_value(row, rate_text(*bytes_per_second).data());
    else show_value(row, may_still_come ? "--" : "Not measured");
}

void TestCard::build(lv_obj_t *page, const TapHandler &on_test_or_stop)
{
    card_ = ui_made(ui_create_card(page, "Speed Test"));
    written_ = add_value(card_, LV_SYMBOL_DOWNLOAD, "Write");
    read_ = add_value(card_, LV_SYMBOL_UPLOAD, "Read");
    status_.build(card_, LV_SYMBOL_REFRESH, "Status", "Not run");
    button_.build(card_, LV_SYMBOL_REFRESH, "Test", on_test_or_stop);
    ui_made(ui_create_note(card_, "Writes and deletes a 256 KB file. Takes longer on a nearly full card."));
}

void TestCard::show(const CardWork &work)
{
    const bool is_hidden = !work.card().is_mounted;
    if (is_hidden != lv_obj_has_flag(card_, LV_OBJ_FLAG_HIDDEN)) lv_obj_set_flag(card_, LV_OBJ_FLAG_HIDDEN, is_hidden);

    const TestResult test = work.test();
    if (work.has_measured()) {
        show_rate(written_, test.written_per_second, work.is_testing());
        show_rate(read_, test.read_per_second, work.is_testing());
    } else {
        hide_row(written_);
        hide_row(read_);
    }
    if (work.is_testing()) status_.show(text_of(test.status), work.progress().percent);
    else status_.show(text_of(test.status));
    button_.show(work.is_testing() ? STOP : "Test speed");
}

bool TestCard::offers_to_stop() const
{
    return button_.says(STOP);
}

}   // namespace sd_card
