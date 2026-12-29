/**
 * @file      Bhi260Signal.cpp
 * @brief     Connects the signal line of the BHI260AP and reads its queue when something waits in it.
 */
#if defined(ARDUINO_T_WATCH_S3_ULTRA) || defined(ARDUINO_T_LORA_PAGER)

#include "Bhi260Signal.h"

#include <Arduino.h>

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
    keepAnswersOffTheLine();
    pinMode(SENSOR_INT, INPUT);
    attachInterrupt(SENSOR_INT, onRise, RISING);
    line_.start();
}

/* The chip also holds the line high for an answer in its status channel, and SensorLib asks it to. update() does not read
 * that channel, so an answer that nobody took would silence the sensor. The driver does not need the line for answers: it
 * asks the register for them (bhy2_hif_wait_status_ready()), as in Bosch's own examples, which set this bit too. */
void Bhi260Signal::keepAnswersOffTheLine()
{
    uint8_t sources = 0;
    int8_t result = bhy2_get_host_interrupt_ctrl(&sources, sensor_.getDev());
    if (result == BHY2_OK) result = bhy2_set_host_interrupt_ctrl(sources | BHY2_ICTL_DISABLE_STATUS_FIFO, sensor_.getDev());
    if (result != BHY2_OK) log_("sensor: answers still raise its signal line, it did not take the setting");
}

bool Bhi260Signal::poll(bool hasSignal)
{
    if (!line_.isReadDue(hasSignal, digitalRead(SENSOR_INT), millis())) return false;
    const bool isRead = sensor_.update();
    if (!isRead && !isFailureTold_) log_("sensor: its queue cannot be read");
    isFailureTold_ = !isRead;
    if (line_.isStuckAfterRead(digitalRead(SENSOR_INT), millis())) log_("sensor: its signal line stays high, however often it is read");
    return true;
}

#endif
