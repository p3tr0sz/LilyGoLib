#include "qr_template.h"

namespace qr_code {

QrTemplate template_in_row(uint32_t row)
{
    switch (row) {
    case 1:  return QrTemplate::WiFi;
    case 2:  return QrTemplate::Position;
    case 3:  return QrTemplate::Custom;
    default: return QrTemplate::Device;
    }
}

QrTemplate template_in_row_without_gnss(uint32_t row)
{
    switch (row) {
    case 1:  return QrTemplate::WiFi;
    case 2:  return QrTemplate::Custom;
    default: return QrTemplate::Device;
    }
}

QrText template_text(QrTemplate kind, const WatchInfo &watch, const QrText &current)
{
    switch (kind) {
    case QrTemplate::Device:   return device_text(watch);
    case QrTemplate::WiFi:     return wifi_text(watch);
    case QrTemplate::Position: return position_text(watch);
    case QrTemplate::Custom:   break;
    }
    return current.is_empty() ? QrText("https://www.lilygo.cc") : current;
}

}   // namespace qr_code
