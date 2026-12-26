/**
 * @file  web_log.h
 * @brief The last log lines, kept by the web desktop for GET /api/logs (web_tool_system.cpp).
 */
#pragma once

/* Thread-safe. web_plat_log() feeds it too. */
void web_log_add(const char *line);
