/**
 * @file  log_tail.cpp
 * @brief The last lines of the log for the Terminal (log_tail.h).
 */
#include "log_tail.h"

void append_log_tail(const LineRing &log, uint32_t count, std::string &out)
{
    const LogRange lines = log.tail(count);
    log.for_each(lines, [&](const LogLine &line) { out.append(line.text, line.length) += '\n'; });
    if (lines.count == 0) out += log.has_begun() ? "(no log lines yet)\n" : "(no memory for the log)\n";
}
