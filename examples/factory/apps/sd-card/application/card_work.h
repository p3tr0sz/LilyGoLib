/**
 * @file  card_work.h
 * @brief What a person does with the card: mounting it and testing its speed, one short step after the other, and what is
 *        known of the card meanwhile.
 *
 * It says what to show, and whoever shows it calls step() only once that is on the display: a step holds the thread for up
 * to 2.6 s (CardMount in services/storage/storage.h). Leaving it in the middle is fine: a mount ends with the speed that it
 * is at, and the file of a test is removed.
 */
#pragma once

#include "core/app/typed_buffer.h"
#include "core/time/clock.h"
#include "services/display/display.h"
#include "services/storage/storage.h"

#include <optional>

namespace sd_card {

/* What the app declares: one block of a SpeedTest. Internal, so that nothing but the card is measured. */
inline constexpr TypedBuffer<uint8_t> TEST_BLOCK = { 0, "speed test", SpeedTest::BLOCK_BYTES, MemoryKind::Internal };

/* Nothing: it is not known, and the page does not show it. */
struct CardDetails {
    std::optional<uint32_t> bus_speed_hz;
    std::optional<uint64_t> free_bytes;
};

enum class TestStatus : uint8_t { NotRun, Running, Stopped, Done, NoFile, CardFull, WriteFailed, ReadFailed };

/* Of the last test on this card. Nothing in a number: this test did not measure it. */
struct TestResult {
    TestStatus status = TestStatus::NotRun;
    std::optional<uint32_t> written_per_second, read_per_second;        /* bytes */
};

/* What one that runs is at. next_speed_hz only of a mount. */
struct Progress {
    int percent;
    uint32_t next_speed_hz;
};

class CardWork {
public:
    /* All of it outlives this. */
    CardWork(CardStorage &storage, Clock clock, const AppMemory &memory);
    CardWork(const CardWork &) = delete;
    CardWork &operator=(const CardWork &) = delete;

    void look();                            /* twice a second, and before it is shown after a while */
    void read_details_again();              /* with the next step */

    void start_mount();                     /* both do nothing while something is going on. Nobody can stop a mount: a step */
    void start_test();                      /* of it takes longer than a tap, which then is not heard */
    void stop_test();

    void step();
    bool has_next_step() const { return is_mounting() || is_testing() || wants_details_ || is_in_doubt(); }

    const CardState &card() const { return card_; }
    const CardDetails &details() const { return details_; }
    TestResult test() const;
    bool has_measured() const { return has_measured_; }                 /* a test on this card that has ended */

    bool is_mounting() const { return mount_.has_value(); }
    bool is_testing() const { return test_.has_value(); }
    Progress progress() const;

private:
    void forget_card();
    void step_mount();
    void step_test();
    void end_test(TestStatus how);
    void read_details();
    bool is_in_doubt() const { return was_in_doubt_ || storage_.may_be_gone(); }

    CardStorage &storage_;
    const Clock clock_;
    BufferObjects<uint8_t> block_;

    CardState card_;
    bool was_in_doubt_ = false;                         /* card_. The loop of the watch may know more by now */
    CardDetails details_;
    bool wants_details_ = false;
    TestResult last_test_;
    bool has_measured_ = false;

    std::optional<ScreenStaysOn> until_the_result_;     /* while something is going on: a person waits for it */
    std::optional<CardMount> mount_;                    /* one of the two at most */
    std::optional<SpeedTest> test_;                     /* before block_ */
};

}   // namespace sd_card
