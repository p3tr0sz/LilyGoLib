/**
 * @file  bluetooth_need.h
 * @brief The internal RAM Bluetooth needs in one piece. ble_guard.cpp refuses to start it below this (and explains
 *        how the figure was measured), and memory tracking warns when the largest block falls below it.
 */
#pragma once

#include <cstddef>

constexpr size_t kBluetoothLargestBlock = 20 * 1024;
