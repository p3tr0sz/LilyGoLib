/**
 * @file  netif.h
 * @brief lwIP's loopback, as far as loopback_revival.cpp uses it (esp_timer.h).
 */
#pragma once

struct pbuf;

struct netif {
    struct pbuf *loop_first, *loop_last;
};

struct netif *netif_find(const char *name);
void netif_poll(struct netif *netif);
