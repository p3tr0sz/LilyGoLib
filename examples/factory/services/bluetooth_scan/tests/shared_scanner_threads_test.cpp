#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  shared_scanner_threads_test.cpp
 * @brief The shared scanner with a Bluetooth task, the UI and a background task at once; also under the thread
 *        sanitizer. The listeners live on the heap, so a call after stop() is a call into freed memory.
 */
#include "tools/host_test.h"

#include "fake_radio.h"

#include <atomic>
#include <condition_variable>
#include <list>
#include <memory>
#include <thread>

namespace {

/* Reports all the time, with the number it saw last, also when that scan is over; ends a scan now and then. */
class BusyRadio final : public ScanRadio {
public:
    BusyRadio() : task_([this] { run(); }) {}
    ~BusyRadio() { switch_off(); }

    /* Before the scanner goes: on the watch it stays for good. */
    void switch_off()
    {
        is_closing_ = true;
        if (task_.joinable()) task_.join();
    }

    bool is_in_this_build() const override { return true; }

    ScanStart start(uint32_t scan, const BluetoothScanSettings &, ScanRadioEvents &events) override
    {
        calls_at_once_++;
        if (calls_at_once_ != 1) overlapped = true;
        events_ = &events;
        scan_ = scan;
        calls_at_once_--;
        return ++starts % 7 ? ScanStart::Started : ScanStart::Failed;
    }

    void cancel() override
    {
        calls_at_once_++;
        if (calls_at_once_ != 1) overlapped = true;
        std::this_thread::yield();
        calls_at_once_--;
    }

    std::atomic<bool> overlapped{ false };
    std::atomic<int> starts{ 0 };

private:
    void run()
    {
        for (uint32_t round = 0; !is_closing_; round++) {
            ScanRadioEvents *events = events_;
            const uint32_t scan = scan_;
            std::this_thread::yield();
            if (!events) continue;
            if (round % 5 == 4) events->radio_ended(scan, ScanEnd::Finished);
            else events->radio_heard(scan, report_of(1));
        }
    }

    std::atomic<ScanRadioEvents *> events_{ nullptr };
    std::atomic<uint32_t> scan_{ 0 };
    std::atomic<int> calls_at_once_{ 0 };
    std::atomic<bool> is_closing_{ false };
    std::thread task_;
};

/* As an app does it: a mutex of its own around what it heard, which its other task takes to copy it. */
class MutexListener final : public BluetoothScanListener {
public:
    ~MutexListener() { count_ = -1000000; }

    void heard(const BluetoothReport &) noexcept override { add(); }
    void ended(ScanEnd) noexcept override
    {
        add();
        ends_++;
    }

    int copy()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return count_;
    }
    int ends() const { return ends_; }

private:
    void add()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        count_++;
    }

    std::mutex mutex_;
    int count_ = 0;
    std::atomic<int> ends_{ 0 };
};

struct Tally {
    int started = 0;
    int ended_twice = 0;
};

Tally open_and_close(SharedScanner &scanner, ScanFor who, int rounds)
{
    Tally tally;
    BluetoothScanSettings settings;
    settings.who = who;
    for (int round = 0; round < rounds; round++) {
        auto listener = std::make_unique<MutexListener>();
        if (scanner.start(settings, *listener) == ScanStart::Started) tally.started++;
        for (int look = 0; look < round % 4; look++) listener->copy();
        if (round % 3 == 0) std::this_thread::yield();
        scanner.stop(*listener);
        if (listener->ends() > 1) tally.ended_twice++;
    }
    return tally;
}

constexpr int ROUNDS = 3000;

/* A door between two tasks. */
class Gate {
public:
    void open()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        is_open_ = true;
        opened_.notify_all();
    }

    /* false: still closed after this time. */
    bool wait(std::chrono::milliseconds limit = std::chrono::seconds(20))
    {
        std::unique_lock<std::mutex> lock(mutex_);
        return opened_.wait_for(lock, limit, [this] { return is_open_; });
    }

private:
    std::mutex mutex_;
    std::condition_variable opened_;
    bool is_open_ = false;
};

}   // namespace

TEST(shared_scanner_never_calls_a_listener_after_stop_with_tasks_starting_and_stopping_at_once)
{
    BusyRadio radio;
    SharedScanner scanner(radio);
    Tally desktop, sentinel;
    std::thread desktop_task([&] { desktop = open_and_close(scanner, ScanFor::Background, ROUNDS); });
    std::thread sentinel_task([&] { sentinel = open_and_close(scanner, ScanFor::Background, ROUNDS); });
    const Tally app = open_and_close(scanner, ScanFor::OpenApp, ROUNDS);
    desktop_task.join();
    sentinel_task.join();
    EXPECT_TRUE(app.started > ROUNDS / 2);
    EXPECT_TRUE(desktop.started + sentinel.started > 0);
    EXPECT_EQ(app.ended_twice + desktop.ended_twice + sentinel.ended_twice, 0);
    EXPECT_FALSE(radio.overlapped.load());
    EXPECT_TRUE(scanner.wait_until_free(std::chrono::milliseconds(0)));
    radio.switch_off();
}

TEST(shared_scanner_stop_waits_for_the_report_being_delivered)
{
    FakeRadio radio;
    SharedScanner scanner(radio);
    FakeListener app;
    Gate is_in_heard, may_return, has_stopped;
    app.during_heard = [&] {
        is_in_heard.open();
        may_return.wait();
    };
    scanner.start(for_the_app(), app);
    std::thread bluetooth([&] { radio.hear(1); });
    EXPECT_TRUE(is_in_heard.wait());
    std::thread ui([&] {
        scanner.stop(app);
        has_stopped.open();
    });
    EXPECT_FALSE(has_stopped.wait(std::chrono::milliseconds(30)));
    may_return.open();
    EXPECT_TRUE(has_stopped.wait());
    ui.join();
    bluetooth.join();
    EXPECT_EQ(radio.log, "start cancel ");
}

/* The radio may take seconds to start. */
TEST(shared_scanner_stop_of_who_does_not_scan_does_not_wait_for_the_radio)
{
    FakeRadio radio;
    SharedScanner scanner(radio);
    FakeListener app, background;
    Gate is_starting, may_go_on, has_stopped;
    radio.during_start = [&] {
        is_starting.open();
        may_go_on.wait();
    };
    std::thread ui([&] { scanner.start(for_the_app(), app); });
    EXPECT_TRUE(is_starting.wait());
    std::thread desktop([&] {
        scanner.stop(background);
        has_stopped.open();
    });
    EXPECT_TRUE(has_stopped.wait(std::chrono::seconds(2)));
    may_go_on.open();
    desktop.join();
    ui.join();
    EXPECT_EQ(radio.log, "start ");
}

/* The background scan has just ended and is being told so, when the app starts. */
TEST(shared_scanner_app_takes_over_from_a_scan_that_is_just_ending)
{
    for (int round = 0; round < 500; round++) {
        FakeRadio radio;
        SharedScanner scanner(radio);
        FakeListener app;
        auto background = std::make_unique<FakeListener>();
        scanner.start(BluetoothScanSettings(), *background);
        ScanRadioEvents &events = *radio.events;
        const uint32_t scan = radio.scan;
        std::thread bluetooth([&] { events.radio_ended(scan, ScanEnd::Finished); });
        const ScanStart result = scanner.start(for_the_app(), app);
        scanner.stop(*background);
        const std::string told = background->log;
        background.reset();
        bluetooth.join();
        if (result != ScanStart::Started || !app.log.empty() || (told != "finished " && told != "taken over ")) {
            EXPECT_EQ(told, "finished or taken over, once");
            return;
        }
    }
}

/* The other task holds its mutex to copy, again and again, but never while it stops: nothing hangs. */
TEST(shared_scanner_does_not_hang_when_the_listener_takes_a_mutex_of_its_own)
{
    BusyRadio radio;
    SharedScanner scanner(radio);
    MutexListener listener;
    int copies = 0;
    for (int round = 0; round < 2000; round++) {
        scanner.start(for_the_app(), listener);
        copies += listener.copy() >= 0;
        scanner.stop(listener);
        const int after = listener.copy();
        std::this_thread::yield();
        if (listener.copy() != after) EXPECT_EQ(listener.copy(), after);
    }
    radio.switch_off();
    EXPECT_EQ(copies, 2000);
}

/* Rule 3 of bluetooth_scan.h. During every call another task asks the scanner something, which takes its lock. */
TEST(shared_scanner_calls_listeners_and_the_radio_without_its_lock)
{
    struct Visitor {
        Gate got_in;
        std::thread task;
    };
    std::list<Visitor> visitors;
    FakeRadio radio;
    SharedScanner scanner(radio);
    FakeListener app, background;
    int kept_out = 0;
    const auto visit = [&] {
        Visitor &visitor = visitors.emplace_back();
        visitor.task = std::thread([&] {
            scanner.wait_until_free(std::chrono::milliseconds(0));
            visitor.got_in.open();
        });
        if (!visitor.got_in.wait(std::chrono::seconds(2))) kept_out++;
    };
    radio.during_start = radio.during_cancel = visit;
    app.during_heard = app.during_ended = background.during_ended = visit;

    scanner.start(BluetoothScanSettings(), background);
    scanner.start(for_the_app(), app);
    radio.hear(1);
    radio.end();
    scanner.start(for_the_app(), app);
    scanner.stop(app);
    for (Visitor &visitor : visitors) visitor.task.join();
    EXPECT_EQ(background.log, "taken over ");
    EXPECT_EQ(app.log, "1 finished ");
    EXPECT_EQ(radio.log, "start cancel start start cancel ");
    EXPECT_EQ(visitors.size(), 8u);
    EXPECT_EQ(kept_out, 0);
}
#endif
