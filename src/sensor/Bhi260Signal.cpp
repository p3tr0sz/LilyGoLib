/**
 * @file      Bhi260Signal.cpp
 * @brief     Connects the signal line of the BHI260AP and reads its queue when something waits in it.
 */
#if defined(ARDUINO_T_WATCH_S3_ULTRA) || defined(ARDUINO_T_LORA_PAGER)

#include "Bhi260Signal.h"

#include <Arduino.h>
#include <stdio.h>
#include <string.h>

#include "../LilyGoLog.h"

namespace
{

void logToSerial(const char *line)
{
    LILYGO_LOG_W("%s", line);
    (void)line;
}

}

void Bhi260Signal::logTo(Log log)
{
    log_ = log;
}

void Bhi260Signal::begin(void (*onRise)())
{
    if (!log_) log_ = logToSerial;
    giveEachEntryASize();
    keepAnswersOffTheLine();
    pinMode(SENSOR_INT, INPUT);
    attachInterrupt(SENSOR_INT, onRise, RISING);
    line_.start();
}

/* The driver goes from one entry of the queue to the next by the size of its kind, and has 0 for a kind that the chip did not name
 * at its start. With such an entry it stays where it is for ever, and the watch with it (seen on 2026-12-31: kind 8 in the status
 * channel, after a sleep). With 1 it goes on, at worst through some bytes that mean nothing. */
void Bhi260Signal::giveEachEntryASize()
{
    for (uint8_t &size : sensor_.getDev()->event_size) {
        if (size == 0) size = 1;
    }
}

/* SensorLib has the chip raise the line for answers in its status channel too. Nobody needs that: the driver asks a register
 * whether an answer is there (bhy2_hif_wait_status_ready()), and Bosch's own examples set this bit as well. Seen on the watch:
 * with it an answer comes in 2 ms, is read, and the line stays low. It is not known to help against an answer that nobody
 * takes out of the chip: no event may come then, and the line watch sees a low line. So nobody may leave one there. */
void Bhi260Signal::keepAnswersOffTheLine()
{
    uint8_t sources = 0;
    int8_t result = bhy2_get_host_interrupt_ctrl(&sources, sensor_.getDev());
    if (result == BHY2_OK) result = bhy2_set_host_interrupt_ctrl(sources | BHY2_ICTL_DISABLE_STATUS_FIFO, sensor_.getDev());
    if (result != BHY2_OK) log_("sensor: answers still raise its signal line, it did not take the setting");
}

/* The driver's text has two lines, the log wants one. */
void Bhi260Signal::logFailure()
{
    char line[168];
    snprintf(line, sizeof(line), "sensor: its queue cannot be read: %s", sensor_.getError());
    size_t length = strlen(line);
    while (length > 0 && line[length - 1] == '\n') line[--length] = 0;
    for (char *end = line; (end = strchr(end, '\n'));) *end = ' ';
    log_(line);
}

bool Bhi260Signal::poll(bool hasSignal)
{
    if (!line_.isReadDue(hasSignal, digitalRead(SENSOR_INT), millis())) return false;
    const bool isRead = sensor_.update();
    if (!isRead && !isFailureTold_) logFailure();
    isFailureTold_ = !isRead;
    if (line_.isStuckAfterRead(digitalRead(SENSOR_INT), millis())) log_("sensor: its signal line stays high, however often it is read");
    return true;
}

#endif
