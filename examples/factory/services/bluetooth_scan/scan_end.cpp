#include "scan_end.h"

ScanEnd scan_end(int reason, HostState host) noexcept
{
    if (host == HostState::Stopping) return ScanEnd::BluetoothOff;
    return reason == 0 && host == HostState::Working ? ScanEnd::Finished : ScanEnd::Interrupted;
}
