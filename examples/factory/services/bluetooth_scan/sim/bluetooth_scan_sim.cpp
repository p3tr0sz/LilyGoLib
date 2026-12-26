/**
 * @file  bluetooth_scan_sim.cpp
 * @brief The simulator has no Bluetooth to scan with.
 */
#ifndef ARDUINO

#include "../no_radio.h"
#include "../shared_scanner.h"

BluetoothScanner &bluetooth_scanner()
{
    static NoRadio radio;
    /* Never destroyed: an app that is open when the simulator quits is closed after the other objects are gone. */
    static SharedScanner &scanner = *new SharedScanner(radio);
    return scanner;
}

#endif /* !ARDUINO */
