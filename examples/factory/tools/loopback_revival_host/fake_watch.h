/**
 * @file  fake_watch.h
 * @brief lwIP's loopback, the box of its task, and a clock, for loopback_revival_host_test.cpp. Nothing goes on by itself: a
 *        test says when time passes and when lwIP's task gets to work.
 */
#pragma once

#include <deque>
#include <vector>

constexpr int BOX_PLACES = 32;              /* CONFIG_LWIP_TCPIP_RECVMBOX_SIZE */
constexpr int LOOPBACK_PLACES = 8;          /* CONFIG_LWIP_LOOPBACK_MAX_PBUFS */

struct FakeWatch {
    struct Question {
        void (*function)(void *arg);
        void *arg;
    };

    FakeWatch();                            /* a watch that has just started */

    /* One message of the web server to itself. false: lwIP refuses it, and says so. */
    bool send(int message);
    void fill_box();
    void lwip_answers_one();
    void lwip_works();                      /* until its box is empty */

    /* The timers run, on time. With works: lwIP's task too, as ever. */
    void time_passes(int ms);
    void time_passes_while_lwip_works(int ms);
    void sleeps(int ms);                    /* light sleep: the clock goes on, no task does */

    std::deque<Question> box;
    std::vector<int> arrived;
    bool has_memory = true, has_memory_for_questions = true;
    bool timers_start = true, has_loopback = true;
    int timers = 0;                         /* that exist */
    int timer_calls = 0;
    int polls = 0;                          /* how often lwIP's queue was emptied */
};
extern FakeWatch watch;
