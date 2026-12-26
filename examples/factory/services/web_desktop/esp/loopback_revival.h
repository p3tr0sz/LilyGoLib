/**
 * @file  loopback_revival.h
 * @brief Delivers the messages to itself that lwIP has forgotten, while the web server runs.
 *
 * Such messages, over the loopback, wake the thread of esp_http_server. lwIP puts one into a queue and asks its own task to
 * deliver it. But when that task's box is full at this moment, or the message got the last memory and the question none,
 * the question is lost without a word, and lwIP asks again only when its queue was empty: from then on no event and no stop
 * would reach the server until a restart (netif_loop_output() of lwIP 2.1.2 in IDF 4.4.7; IDF 5.4 asks again with the next
 * message). So lwIP's task is asked to look into that queue every 200 ms.
 *
 * With esp_timer, because it goes on by itself: a look that finds no place in the box is lost too, and the next one comes.
 * lwIP's own sys_timeout() takes memory for every turn, and restarts the watch when there is none.
 */
#pragma once

#include <esp_timer.h>

#include <atomic>

/* It has to live for ever: after stop() a last look can still be on its way. That one touches only this and lwIP's
 * loopback, which is never taken down. UI thread. */
class LoopbackRevival {
public:
    /* false: there is no memory for it, and nothing has started. */
    bool start();
    void stop();

    /* For the log: about how often it found something since the watch started. Only the first time and each time that number
     * has doubled, otherwise 0. Too low when there was no place for a second look, as nobody knows then whether the message
     * was forgotten. Too high when between the two looks a normal message got the address of the one before. */
    int worth_telling();

private:
    static void on_timer(void *revival);        /* on the task of esp_timer, the next two on lwIP's */
    static void look(void *revival);
    static void look_again(void *revival);

    esp_timer_handle_t timer_ = nullptr;
    std::atomic<bool> is_looking_{false};
    const void *waiting_ = nullptr;             /* lwIP's task */
    std::atomic<int> found_{0};
    int told_ = 0;
};
