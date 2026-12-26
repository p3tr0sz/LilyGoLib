/**
 * @file      web_control_port.cpp
 * @brief     Another port for the web server's messages at every start (web_control_port.h).
 */
#include "web_control_port.h"

uint16_t next_control_port()
{
    static uint16_t s_next = 0;
    const uint16_t port = FIRST_CONTROL_PORT + s_next;
    s_next = (s_next + 1) % CONTROL_PORTS;
    return port;
}
