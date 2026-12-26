#include "qr_text.h"

#include <stdio.h>
#include <string.h>

namespace qr_code {

void QrText::append(const char *text)
{
    if (!text) return;
    while (*text && length_ < MAX_LENGTH) text_[length_++] = *text++;
    text_[length_] = '\0';
}

void QrText::append_escaped(const char *text)
{
    if (!text) return;
    for (; *text; text++) {
        const char pair[] = { '\\', *text, '\0' };
        const bool is_separator = strchr("\\;,:", *text) != nullptr;
        if (length_ + (is_separator ? 2 : 1) > MAX_LENGTH) return;
        append(is_separator ? pair : pair + 1);
    }
}

QrText device_text(const WatchInfo &watch)
{
    const MacAddress mac = watch.mac_address();
    char mac_line[24];
    snprintf(mac_line, sizeof(mac_line), "\nMAC:%02X:%02X:%02X:%02X:%02X:%02X",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    QrText text("Device:");
    text.append(watch.device_name());
    text.append(mac_line);
    WiFiNetwork network = {};
    if (watch.find_network(network)) {
        text.append("\nSSID:");
        text.append(network.name);
        text.append("\nIP:");
        text.append(network.ip);
    }
    return text;
}

QrText wifi_text(const WatchInfo &watch)
{
    WiFiNetwork network = {};
    if (!watch.find_network(network)) return QrText("WiFi is not connected");
    QrText text("WIFI:T:nopass;S:");
    text.append_escaped(network.name);
    text.append(";;");
    return text;
}

QrText position_text(const WatchInfo &watch)
{
    if (!watch.has_gnss()) return QrText("GNSS is disabled");
    Position position = {};
    if (!watch.find_position(position)) return QrText("GNSS fix is not available");
    char text[64];
    snprintf(text, sizeof(text), "geo:%.6f,%.6f", position.latitude, position.longitude);
    return QrText(text);
}

}   // namespace qr_code
