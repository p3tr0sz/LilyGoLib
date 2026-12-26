#include "scan_end.h"

ScanEnd scan_end(int reason, ChipSync sync) noexcept
{
    return reason == 0 && sync == ChipSync::InSync ? ScanEnd::Finished : ScanEnd::BluetoothLost;
}
