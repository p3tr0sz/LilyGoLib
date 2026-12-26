#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_recallable_part.cpp
 * @brief Host tests for recallable_part with real threads: the UI thread (the test itself) takes the microphone
 *        back from a recorder's worker, whatever that worker is doing. Also run under the thread sanitizer.
 *
 * A Gate holds the worker at one place until the test opens it, so nothing depends on how fast the computer is.
 */
#include "host_test.h"

#include "../lifecycle/app_lease.h"
#include "../lifecycle/part_hold.h"
#include "../lifecycle/recallable_part.h"
#include "../lifecycle/watch_parts.h"

#include <atomic>
#include <thread>

namespace {

using std::chrono::milliseconds;

const milliseconds LONG(20000);          /* never reached: a test that needs it hangs in the block under test */
const milliseconds SHORT(20);

class Gate {
public:
    void open()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        is_open_ = true;
        opened_.notify_all();
    }

    void wait()
    {
        std::unique_lock<std::mutex> lock(mutex_);
        opened_.wait(lock, [this] { return is_open_; });
    }

private:
    std::mutex mutex_;
    std::condition_variable opened_;
    bool is_open_ = false;
};

std::atomic<int> s_reads{0};             /* reads of the microphone that are running now */
std::atomic<int> s_closed{0};
std::atomic<int> s_closed_during_a_read{0};

void switch_off(void)
{
    if (s_reads > 0) s_closed_during_a_read++;
    s_closed++;
}

/* The microphone a recorder's worker reads from, just opened. */
struct Microphone : RecallablePart {
    Microphone() : RecallablePart(switch_off)
    {
        s_reads = 0;
        s_closed = 0;
        s_closed_during_a_read = 0;
        opened();
    }
};

/* One read, which takes as long as `while_reading`. false: the microphone was called back. */
template <typename WhileReading>
bool read_once(RecallablePart &part, WhileReading while_reading)
{
    RecallablePart::Use use(part);
    if (!use) return false;
    s_reads++;
    while_reading();
    s_reads--;
    return true;
}

bool read_once(RecallablePart &part)
{
    return read_once(part, [] {});
}

}  // namespace

TEST(part_comes_back_although_the_worker_has_not_started)
{
    Microphone microphone;
    EXPECT_FALSE(microphone.is_closed());
    EXPECT_TRUE(microphone.take_back(LONG));
    EXPECT_EQ(s_closed, 1);
    std::thread late_worker([&] {
        EXPECT_FALSE(read_once(microphone));
        microphone.call_back();                             /* its end: nothing left to do */
    });
    late_worker.join();
    EXPECT_EQ(s_closed, 1);
}

TEST(part_comes_back_when_the_running_read_ends)
{
    Microphone microphone;
    Gate is_reading;
    std::thread worker([&] {
        read_once(microphone, [&] { is_reading.open(); });
        while (read_once(microphone, [] { std::this_thread::sleep_for(SHORT); })) {}
    });
    is_reading.wait();
    EXPECT_TRUE(microphone.take_back(LONG));
    EXPECT_TRUE(microphone.is_closed());
    EXPECT_EQ(s_closed_during_a_read, 0);
    worker.join();
    EXPECT_EQ(s_closed, 1);
}

/* Whoever waits is woken by the end of the read, and does not sit there until the limit. */
TEST(part_comes_back_as_soon_as_the_read_ends)
{
    Microphone microphone;
    Gate is_reading;
    std::thread worker([&] {
        read_once(microphone, [&] {
            is_reading.open();
            std::this_thread::sleep_for(SHORT);             /* the wait below starts meanwhile */
        });
    });
    is_reading.wait();
    const auto started = std::chrono::steady_clock::now();
    EXPECT_TRUE(microphone.take_back(LONG));
    EXPECT_TRUE(std::chrono::steady_clock::now() - started < LONG / 2);
    worker.join();
}

/* It would end the claim of the read that is still running, and the microphone would close under it. */
TEST(no_read_is_granted_after_the_call_back_while_another_runs)
{
    Microphone microphone;
    Gate is_reading, read_ends;
    std::thread worker([&] {
        read_once(microphone, [&] {
            is_reading.open();
            read_ends.wait();
        });
    });
    is_reading.wait();
    microphone.call_back();
    EXPECT_FALSE(read_once(microphone));
    EXPECT_FALSE(microphone.is_closed());
    read_ends.open();
    worker.join();
    EXPECT_TRUE(microphone.is_closed());
    EXPECT_EQ(s_closed, 1);
    EXPECT_EQ(s_closed_during_a_read, 0);
}

/* The write ends only after the part is back: waiting for the card would hang here. */
TEST(part_comes_back_while_the_worker_writes_to_a_slow_card)
{
    Microphone microphone;
    Gate is_writing, card_is_done;
    std::thread worker([&] {
        read_once(microphone);
        is_writing.open();
        card_is_done.wait();
        EXPECT_FALSE(read_once(microphone));
        microphone.call_back();
    });
    is_writing.wait();
    EXPECT_TRUE(microphone.take_back(LONG));
    EXPECT_EQ(s_closed, 1);
    card_is_done.open();
    worker.join();
    EXPECT_EQ(s_closed, 1);
}

TEST(part_that_does_not_come_back_closes_when_the_read_ends)
{
    Microphone microphone;
    Gate is_reading, read_ends;
    std::thread worker([&] {
        read_once(microphone, [&] {
            is_reading.open();
            read_ends.wait();
        });
    });
    is_reading.wait();
    EXPECT_FALSE(microphone.take_back(SHORT));
    EXPECT_FALSE(microphone.is_closed());
    EXPECT_EQ(s_closed, 0);
    read_ends.open();
    worker.join();
    EXPECT_TRUE(microphone.is_closed());
    EXPECT_EQ(s_closed, 1);
    EXPECT_EQ(s_closed_during_a_read, 0);
}

TEST(part_can_be_opened_again)
{
    Microphone microphone;
    EXPECT_TRUE(microphone.take_back(LONG));
    EXPECT_FALSE(read_once(microphone));
    microphone.opened();
    EXPECT_TRUE(read_once(microphone));
    microphone.call_back();
    EXPECT_TRUE(microphone.is_closed());
    EXPECT_EQ(s_closed, 2);
}

TEST(part_that_is_closed_already_is_back_at_once)
{
    Microphone microphone;
    microphone.call_back();
    microphone.call_back();
    EXPECT_TRUE(microphone.take_back(milliseconds(0)));
    EXPECT_EQ(s_closed, 1);
}

/* The worker is done by itself in the moment the UI thread takes the part back. */
TEST(part_closes_once_whoever_ends_first)
{
    Microphone microphone;
    for (int round = 1; round <= 300; round++) {
        std::thread worker([&] {
            for (int i = 0; i < 5 && read_once(microphone); i++) std::this_thread::yield();
            microphone.call_back();
        });
        EXPECT_TRUE(microphone.take_back(LONG));
        worker.join();
        EXPECT_EQ(s_closed, round);
        microphone.opened();
    }
    EXPECT_EQ(s_closed_during_a_read, 0);
}

/* ---- together with the claim, as the web desktop's recorder uses both */

namespace {

struct Recording {
    Recording(void (*let_go)(void)) : hold(microphone_part, "the web desktop", let_go)
    {
        EXPECT_TRUE(hold.take(nullptr));
    }
    void give_back_if_closed() { if (microphone.is_closed()) hold.give_back(); }

    Microphone microphone;
    PartHold hold;
};

Recording *s_recording = nullptr;

void end_recording(void)
{
    s_recording->microphone.take_back(SHORT);
    s_recording->give_back_if_closed();
}

bool recorder_app_opens(void)
{
    app_lease_t lease = APP_LEASE_EMPTY;
    const bool is_open = app_lease_acquire(&lease, recording_app_resources, nullptr);
    app_lease_release(&lease);
    return is_open;
}

}  // namespace

TEST(app_opens_although_the_worker_still_needs_the_ui_thread_for_its_file)
{
    Recording recording(end_recording);
    s_recording = &recording;
    Gate has_stopped, ui_thread_is_free;
    std::thread worker([&] {
        while (read_once(recording.microphone)) std::this_thread::yield();
        has_stopped.open();
        ui_thread_is_free.wait();                           /* web_ui_run() */
    });
    EXPECT_TRUE(recorder_app_opens());
    has_stopped.wait();
    ui_thread_is_free.open();
    worker.join();
}

TEST(app_is_refused_until_a_stuck_read_has_ended)
{
    Recording recording(end_recording);
    s_recording = &recording;
    Gate is_reading, read_ends;
    std::thread worker([&] {
        read_once(recording.microphone, [&] {
            is_reading.open();
            read_ends.wait();
        });
    });
    is_reading.wait();
    EXPECT_FALSE(recorder_app_opens());
    EXPECT_TRUE(recording.hold.is_held());                  /* it does use the microphone */
    recording.give_back_if_closed();
    EXPECT_TRUE(recording.hold.is_held());
    read_ends.open();
    worker.join();
    recording.give_back_if_closed();
    EXPECT_FALSE(recording.hold.is_held());
    EXPECT_TRUE(recorder_app_opens());
}

#endif /* LIFECYCLE_HOST_TEST */
