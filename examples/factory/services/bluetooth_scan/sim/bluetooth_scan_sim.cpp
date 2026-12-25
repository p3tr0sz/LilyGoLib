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
    static SharedScanner scanner(radio);
    return scanner;
}

#endif /* !ARDUINO */
