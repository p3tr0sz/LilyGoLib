/**
 * @file      web_control_port.h
 * @brief     The UDP port at which the web server's thread takes its messages: another one at every start.
 *
 * esp_http_server sends itself messages through the loopback, and they carry pointers into the server they were sent to.
 * Should one arrive after a stop, it must not find the next server at its port: that would use freed memory. Nothing on
 * the watch is known to make one so late (docs/next-step-sd-apps-and-memory.md, "Exclusive mode").
 *
 * No other part of the firmware uses the range: DNS 53, DHCP 67 and 68, mDNS 5353, other servers of IDF 32768, and lwIP
 * gives out ports from 49152. Only its DNS client may take any port, for the time of one question.
 */
#pragma once

#include <stdint.h>

constexpr uint16_t FIRST_CONTROL_PORT = 32770;
constexpr uint16_t CONTROL_PORTS = 16;
constexpr int CONTROL_PORT_TRIES = 3;

/* Never the same twice in a row. Always on the same thread. */
uint16_t next_control_port();

/* Calls start(port), and again with the next port while it returns that this one may be taken. */
template <typename Start>
void start_on_a_control_port(Start start)
{
    for (int tries = 0; tries < CONTROL_PORT_TRIES && start(next_control_port()); tries++) {}
}
