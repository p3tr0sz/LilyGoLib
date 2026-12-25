#include "app_past_names.h"

#include <string.h>

struct PastName {
    const char *name;
    const char *id;
};

static constexpr PastName PAST_NAMES[] = {
    { "IR Send", "ir-send" },
    { "IR Record", "ir-recorder" },
    { "IR Recorder", "ir-recorder" },
    { "IR Play", "ir-player" },
    { "IR Player", "ir-player" },
    { "NRF24", "nrf24" },
    { "Mi Light Bar", "mi-light-bar" },
    { "Radio", "fm-radio" },
    { "Compass", "compass" },
    { "BLE Scan", "ble-scan" },
    { "BLE Scanner", "ble-scan" },
    { "BLE HID", "ble-hid" },
    { "Trackball", "trackball" },
    { "NFC", "nfc" },
    { "PN532", "pn532" },
    { "NFC Card", "nfc-card" },
    { "Recorder", "recorder" },
    { "DisplayTest", "display-test" },
    { "Display Test", "display-test" },
    { "I2C Scan", "i2c-scan" },
    { "I2C Scanner", "i2c-scan" },
    { "Stopwatch", "stopwatch" },
    { "Timer", "timer" },
    { "Alarm", "alarm" },
    { "Clock Tools", "alarm" },             /* split into Stopwatch, Timer and Alarm on the watch */
    { "QRCode", "qr-code" },
    { "QR Code", "qr-code" },
    { "SD Info", "sd-card" },
    { "SD Card", "sd-card" },
    { "File Manager", "files" },
    { "Files", "files" },
    { "USB Disk", "usb-disk" },
    { "BadUSB", "bad-usb" },
    { "Setting", "settings" },
    { "Settings", "settings" },
    { "WiFi", "wifi" },
    { "WiFi Analyzer", "wifi-analyzer" },
    { "WiFi Tools", "wifi-tools" },
    { "Terminal", "terminal" },
    { "Scripts", "scripts" },
    { "Automation", "automation" },
    { "Authenticator", "authenticator" },
    { "Wardrive", "wardrive" },
    { "Help", "help" },
    { "WiFi Sniffer", "wifi-sniffer" },
    { "Airspace", "airspace" },
    { "Sentinel", "sentinel" },
    { "Presence", "presence" },
    { "FIDO2 Key", "fido2-key" },
    { "Evil Portal", "evil-portal" },
    { "Deauth Flood", "deauth-flood" },
    { "Beacon Spam", "beacon-spam" },
    { "Keyboard", "keyboard" },
    { "Player", "player" },
    { "Net Radio", "net-radio" },
    { "I2S Test", "i2s-test" },
    { "Music Eyes", "music-eyes" },
    { "NES", "nes" },
    { "LED Strip", "led-strip" },
    { "Sub-G", "sub-ghz" },
    { "LoRa", "lora-hub" },
    { "LoRa Hub", "lora-hub" },
    { "LoRaWAN", "lorawan" },
    { "Walkie", "walkie-talkie" },
    { "Walkie Talkie", "walkie-talkie" },
    { "GNSS", "gnss" },
    { "Track Log", "track-log" },
    { "Monitor", "monitor" },
    { "Vibration", "vibration" },
    { "INA219", "ina219" },
    { "Thermal", "thermal-camera" },
    { "MAX30102", "max30102" },
    { "Power", "power" },
    { "Mic", "microphone" },
    { "IMU", "motion-sensor" },
    { "Accel", "motion-sensor" },
    { "Sensor", "motion-sensor" },
};

uint32_t app_text_hash(const char *text)
{
    uint32_t hash = 2166136261u;
    for (; text && *text; text++) {
        hash ^= (uint8_t)*text;
        hash *= 16777619u;
    }
    return hash;
}

const char *app_id_of_past_name(const char *name)
{
    for (const PastName &past : PAST_NAMES) {
        if (name && strcmp(past.name, name) == 0) return past.id;
    }
    return nullptr;
}

const char *app_id_of_past_name_hash(uint32_t hash)
{
    for (const PastName &past : PAST_NAMES) {
        if (app_text_hash(past.name) == hash) return past.id;
    }
    return nullptr;
}
