/**
 * @file      ble_hid_helper.cpp
 * @author    Lewis He (lewishe@outlook.com)
 * @license   MIT
 * @copyright Copyright (c) 2026  ShenZhen XinYuan Electronic Technology Co., Ltd
 * @date      2026-09-08
 * @brief     Board-independent BLE keyboard and mouse HID transport.
 */
#include "ble_hid_helper.h"
#include "hal_interface.h"
#include "services/bluetooth/esp/ble_guard.h"

#if defined(ARDUINO) && !defined(EXCLUDE_BLE_HID)

#include <Arduino.h>
#include <LilyGoLog.h>
#include <NimBLEAdvertisementData.h>
#include <NimBLEAdvertising.h>
#include <NimBLECharacteristic.h>
#include <NimBLEConnInfo.h>
#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>
#include <esp_heap_caps.h>
#include <string.h>
#include <vector>

namespace ble_hid_helper
{
namespace
{
constexpr uint16_t BLE_HID_APPEARANCE = 0x03C0;
// The legacy advertising packet is limited to 31 bytes.  The board-specific
// name and HID UUID fit in the primary packet; Appearance is moved to the
// scan response so scanners that do not merge scan responses still see the
// correct device name.
constexpr char BLE_HID_FALLBACK_NAME[] = "BLE HID";
constexpr uint8_t KEYBOARD_REPORT_ID = 1;
constexpr uint8_t MOUSE_REPORT_ID = 2;
constexpr uint32_t KEYBOARD_REPORT_DELAY_MS = 7;
constexpr uint32_t MOUSE_CLICK_REPORT_DELAY_MS = 7;

volatile bool connected = false;   /* written by NimBLE's host task */
volatile bool active = false;
bool startFailed = false;

void logHeap(const char *stage)
{
    LILYGO_LOG_PRINTF("BLEHID %s heap=%u internal=%u psram=%u\n",
                      stage,
                      static_cast<unsigned>(ESP.getFreeHeap()),
                      static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT)),
                      static_cast<unsigned>(heap_caps_get_free_size(MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)));
}

class ServerCallbacks : public NimBLEServerCallbacks
{
    void onConnect(NimBLEServer *server, NimBLEConnInfo &connInfo) override
    {
        connected = true;
        server->updateConnParams(connInfo.getConnHandle(), 24, 40, 0, 200);
    }

    void onDisconnect(NimBLEServer *, NimBLEConnInfo &, int) override
    {
        connected = false;
        if (active) {
            NimBLEDevice::startAdvertising();
        }
    }
};

class CompositeHid
{
public:
    bool begin(const char *deviceName)
    {
        if (started) {
            return true;
        }

        logHeap("begin");
        if (!NimBLEDevice::isInitialized()) {
            LILYGO_LOG_PRINTF("BLEHID Bluetooth is not up (the app's lease starts it)\n");
            return false;
        }
        forgetObjectsOfAnEarlierStack();

        connected = false;
        active = true;
        server = NimBLEDevice::createServer();
        if (!server) {
            LILYGO_LOG_PRINTF("BLEHID create server failed\n");
            active = false;
            return false;
        }
        server->setCallbacks(&callbacks, false);
        server->advertiseOnDisconnect(false);

        if (!hid) {
            hid = new NimBLEHIDDevice(server);
            if (!hid) {
                LILYGO_LOG_PRINTF("BLEHID create HID failed\n");
                active = false;
                return false;
            }
            hidGeneration = ble_stack_generation();
            keyboardInput = hid->getInputReport(KEYBOARD_REPORT_ID);
            keyboardOutput = hid->getOutputReport(KEYBOARD_REPORT_ID);
            mouseInput = hid->getInputReport(MOUSE_REPORT_ID);
            hid->setManufacturer("LilyGo");
            hid->setPnp(0x02, 0xe502, 0xa112, 0x0210);
            hid->setHidInfo(0x00, 0x02);
            hid->setReportMap(const_cast<uint8_t *>(REPORT_MAP), REPORT_MAP_LENGTH);
            hid->setBatteryLevel(100);
            if (keyboardOutput) {
                uint8_t leds = 0;
                keyboardOutput->setValue(&leds, 1);
            }
        } else {
            if (!keyboardInput) keyboardInput = hid->getInputReport(KEYBOARD_REPORT_ID);
            if (!keyboardOutput) keyboardOutput = hid->getOutputReport(KEYBOARD_REPORT_ID);
            if (!mouseInput) mouseInput = hid->getInputReport(MOUSE_REPORT_ID);
        }

        if (!server->start()) {
            LILYGO_LOG_PRINTF("BLEHID server start failed\n");
            active = false;
            return false;
        }

        started = startAdvertising(deviceName);
        if (!started) {
            active = false;
        }
        return started;
    }

    void end()
    {
        active = false;
        releaseKeyboard();
        connected = false;
        if (NimBLEDevice::isInitialized()) {
            NimBLEDevice::stopAdvertising();
            if (server) {
                server->advertiseOnDisconnect(false);
                server->setCallbacks(nullptr, false);
                const std::vector<uint16_t> peers = server->getPeerDevices();
                for (uint16_t connectionHandle : peers) {
                    server->disconnect(connectionHandle);
                }
            }
        }
        server = nullptr;   /* NimBLE owns it; start() asks for it again */
        started = false;
        mouseButtons = 0;
    }

    bool isStarted() const
    {
        return started;
    }

    bool disconnectAndForget()
    {
        if (!server || !NimBLEDevice::isInitialized()) {
            return false;
        }

        releaseKeyboard();
        const std::vector<uint16_t> peers = server->getPeerDevices();
        bool success = NimBLEDevice::deleteAllBonds();
        for (uint16_t connectionHandle : peers) {
            if (!server->disconnect(connectionHandle)) {
                success = false;
            }
        }
        connected = false;

        if (started && active) {
            NimBLEDevice::startAdvertising();
        }
        LILYGO_LOG_PRINTF("BLEHID disconnect and forget peers=%u result=%d\n",
                          static_cast<unsigned>(peers.size()), success ? 1 : 0);
        return success;
    }

    void moveMouse(int8_t x, int8_t y, int8_t wheel, int8_t horizontalWheel)
    {
        sendMouse(mouseButtons, x, y, wheel, horizontalWheel);
    }

    void clickMouse(uint8_t buttonMask)
    {
        if (!connected) {
            return;
        }
        sendMouse(mouseButtons | buttonMask, 0, 0, 0, 0);
        delay(MOUSE_CLICK_REPORT_DELAY_MS);
        sendMouse(mouseButtons, 0, 0, 0, 0);
        delay(MOUSE_CLICK_REPORT_DELAY_MS);
    }

    void typeChar(char character)
    {
        uint8_t modifier = 0;
        uint8_t key = 0;
        if (!asciiToHid(character, modifier, key)) {
            return;
        }
        sendKey(modifier, key);
        releaseKeyboard();
    }

private:
    /* The HID services and characteristics live in the stack's GATT server, which
     * NimBLEDevice::deinit(true) deletes when the last Bluetooth holder lets go.
     * Objects from an earlier stack are gone: drop the pointers (NimBLEHIDDevice
     * itself owns nothing) and build them again. */
    void forgetObjectsOfAnEarlierStack()
    {
        if (!hid || hidGeneration == ble_stack_generation()) {
            return;
        }
        delete hid;
        hid = nullptr;
        keyboardInput = nullptr;
        keyboardOutput = nullptr;
        mouseInput = nullptr;
    }

    bool startAdvertising(const char *deviceName)
    {
        if (!server) {
            return false;
        }

        NimBLEDevice::setSecurityAuth(false, false, false);
        NimBLEAdvertising *advertising = server->getAdvertising();
        if (!advertising) {
            LILYGO_LOG_PRINTF("BLEHID advertising object missing\n");
            return false;
        }
        advertising->stop();
        advertising->reset();
        advertising->clearData();
        if (!advertising->setPreferredParams(32, 80)) {
            LILYGO_LOG_PRINTF("BLEHID advertising preferred params failed\n");
            return false;
        }

        NimBLEAdvertisementData advertisingData;
        if (!advertisingData.setFlags(BLE_HS_ADV_F_BREDR_UNSUP | BLE_HS_ADV_F_DISC_GEN) ||
                !advertisingData.setName(deviceName && deviceName[0] ? deviceName : BLE_HID_FALLBACK_NAME, true) ||
                !advertisingData.addServiceUUID(NimBLEUUID(static_cast<uint16_t>(0x1812)))) {
            LILYGO_LOG_PRINTF("BLEHID advertising data does not fit\n");
            return false;
        }

        NimBLEAdvertisementData scanData;
        if (!scanData.setAppearance(BLE_HID_APPEARANCE)) {
            LILYGO_LOG_PRINTF("BLEHID scan response data does not fit\n");
            return false;
        }
        if (!advertising->setAdvertisementData(advertisingData) ||
                !advertising->setScanResponseData(scanData) ||
                !advertising->setConnectableMode(BLE_GAP_CONN_MODE_UND)) {
            LILYGO_LOG_PRINTF("BLEHID advertising configuration failed\n");
            return false;
        }
        advertising->enableScanResponse(true);

        if (!advertising->start()) {
            LILYGO_LOG_PRINTF("BLEHID advertising start failed\n");
            return false;
        }
        LILYGO_LOG_PRINTF("BLEHID advertising started name=%s\n",
                          deviceName && deviceName[0] ? deviceName : BLE_HID_FALLBACK_NAME);
        return true;
    }

    void sendMouse(uint8_t buttons, int8_t x, int8_t y, int8_t wheel, int8_t horizontalWheel)
    {
        if (!mouseInput || !connected) {
            return;
        }
        const uint8_t report[5] = {
            buttons,
            static_cast<uint8_t>(x),
            static_cast<uint8_t>(y),
            static_cast<uint8_t>(wheel),
            static_cast<uint8_t>(horizontalWheel),
        };
        mouseInput->setValue(report, sizeof(report));
        mouseInput->notify();
    }

    void sendKey(uint8_t modifier, uint8_t key)
    {
        if (!keyboardInput || !connected) {
            return;
        }
        const uint8_t report[8] = {modifier, 0, key, 0, 0, 0, 0, 0};
        keyboardInput->setValue(report, sizeof(report));
        keyboardInput->notify();
        delay(KEYBOARD_REPORT_DELAY_MS);
    }

    void releaseKeyboard()
    {
        if (!keyboardInput || !connected) {
            return;
        }
        const uint8_t report[8] = {0};
        keyboardInput->setValue(report, sizeof(report));
        keyboardInput->notify();
        delay(KEYBOARD_REPORT_DELAY_MS);
    }

    static bool asciiToHid(char character, uint8_t &modifier, uint8_t &key)
    {
        modifier = 0;
        key = 0;
        if (character >= 'a' && character <= 'z') {
            key = 0x04 + static_cast<uint8_t>(character - 'a');
            return true;
        }
        if (character >= 'A' && character <= 'Z') {
            modifier = 0x02;
            key = 0x04 + static_cast<uint8_t>(character - 'A');
            return true;
        }
        if (character >= '1' && character <= '9') {
            key = 0x1E + static_cast<uint8_t>(character - '1');
            return true;
        }

        switch (character) {
        case '0': key = 0x27; return true;
        case '\n':
        case '\r': key = 0x28; return true;
        case '\b': key = 0x2A; return true;
        case '\t': key = 0x2B; return true;
        case ' ': key = 0x2C; return true;
        case '-': key = 0x2D; return true;
        case '_': modifier = 0x02; key = 0x2D; return true;
        case '=': key = 0x2E; return true;
        case '+': modifier = 0x02; key = 0x2E; return true;
        case '[': key = 0x2F; return true;
        case '{': modifier = 0x02; key = 0x2F; return true;
        case ']': key = 0x30; return true;
        case '}': modifier = 0x02; key = 0x30; return true;
        case '\\': key = 0x31; return true;
        case '|': modifier = 0x02; key = 0x31; return true;
        case ';': key = 0x33; return true;
        case ':': modifier = 0x02; key = 0x33; return true;
        case '\'': key = 0x34; return true;
        case '"': modifier = 0x02; key = 0x34; return true;
        case '`': key = 0x35; return true;
        case '~': modifier = 0x02; key = 0x35; return true;
        case ',': key = 0x36; return true;
        case '<': modifier = 0x02; key = 0x36; return true;
        case '.': key = 0x37; return true;
        case '>': modifier = 0x02; key = 0x37; return true;
        case '/': key = 0x38; return true;
        case '?': modifier = 0x02; key = 0x38; return true;
        case '!': modifier = 0x02; key = 0x1E; return true;
        case '@': modifier = 0x02; key = 0x1F; return true;
        case '#': modifier = 0x02; key = 0x20; return true;
        case '$': modifier = 0x02; key = 0x21; return true;
        case '%': modifier = 0x02; key = 0x22; return true;
        case '^': modifier = 0x02; key = 0x23; return true;
        case '&': modifier = 0x02; key = 0x24; return true;
        case '*': modifier = 0x02; key = 0x25; return true;
        case '(': modifier = 0x02; key = 0x26; return true;
        case ')': modifier = 0x02; key = 0x27; return true;
        default: return false;
        }
    }

    static const uint8_t REPORT_MAP[];
    static const uint16_t REPORT_MAP_LENGTH;
    static ServerCallbacks callbacks;
    NimBLEServer *server = nullptr;
    NimBLEHIDDevice *hid = nullptr;
    NimBLECharacteristic *keyboardInput = nullptr;
    NimBLECharacteristic *keyboardOutput = nullptr;
    NimBLECharacteristic *mouseInput = nullptr;
    uint32_t hidGeneration = 0;   /* the stack generation hid was built on */
    bool started = false;
    uint8_t mouseButtons = 0;
};

const uint8_t CompositeHid::REPORT_MAP[] = {
    0x05, 0x01, 0x09, 0x06, 0xA1, 0x01, 0x85, 0x01,
    0x05, 0x07, 0x19, 0xE0, 0x29, 0xE7, 0x15, 0x00,
    0x25, 0x01, 0x75, 0x01, 0x95, 0x08, 0x81, 0x02,
    0x95, 0x01, 0x75, 0x08, 0x81, 0x03, 0x95, 0x05,
    0x75, 0x01, 0x05, 0x08, 0x19, 0x01, 0x29, 0x05,
    0x91, 0x02, 0x95, 0x01, 0x75, 0x03, 0x91, 0x03,
    0x95, 0x06, 0x75, 0x08, 0x15, 0x00, 0x25, 0x65,
    0x05, 0x07, 0x19, 0x00, 0x29, 0x65, 0x81, 0x00,
    0xC0,
    0x05, 0x01, 0x09, 0x02, 0xA1, 0x01, 0x85, 0x02,
    0x09, 0x01, 0xA1, 0x00, 0x05, 0x09, 0x19, 0x01,
    0x29, 0x05, 0x15, 0x00, 0x25, 0x01, 0x75, 0x01,
    0x95, 0x05, 0x81, 0x02, 0x75, 0x03, 0x95, 0x01,
    0x81, 0x03, 0x05, 0x01, 0x09, 0x30, 0x09, 0x31,
    0x09, 0x38, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08,
    0x95, 0x03, 0x81, 0x06, 0x05, 0x0C, 0x0A, 0x38,
    0x02, 0x15, 0x81, 0x25, 0x7F, 0x75, 0x08, 0x95,
    0x01, 0x81, 0x06, 0xC0, 0xC0,
};

const uint16_t CompositeHid::REPORT_MAP_LENGTH = sizeof(CompositeHid::REPORT_MAP);

ServerCallbacks CompositeHid::callbacks;
CompositeHid compositeHid;
} // namespace

bool start(const char *deviceName)
{
    const bool ok = compositeHid.begin(deviceName && deviceName[0] ? deviceName : "BLE HID");
    if (!ok) {
        compositeHid.end();
    }
    startFailed = !ok;
    LILYGO_LOG_PRINTF("BLEHID start ok=%d\n", ok ? 1 : 0);
    return ok;
}

void stop()
{
    compositeHid.end();
    startFailed = false;
}

State state()
{
    if (startFailed) return State::FAILED;
    if (connected) return State::CONNECTED;
    if (compositeHid.isStarted()) return State::ADVERTISING;
    return State::STOPPED;
}

const char *stateText()
{
    switch (state()) {
    case State::ADVERTISING: return "Advertising";
    case State::CONNECTED: return "Connected";
    case State::FAILED: return "BLE Failed";
    case State::UNAVAILABLE: return "N.A";
    default: return "Stopped";
    }
}

bool isStarted()
{
    return compositeHid.isStarted();
}

bool isConnected()
{
    return connected;
}

bool disconnectAndForget()
{
    return compositeHid.disconnectAndForget();
}

void moveMouse(int8_t x, int8_t y, int8_t wheel, int8_t horizontalWheel)
{
    compositeHid.moveMouse(x, y, wheel, horizontalWheel);
}

void clickMouse(uint8_t buttonMask)
{
    compositeHid.clickMouse(buttonMask);
}

void typeChar(char character)
{
    compositeHid.typeChar(character);
}

} // namespace ble_hid_helper

#else

namespace ble_hid_helper
{
bool start(const char *) { return false; }
void stop() {}
State state() { return State::UNAVAILABLE; }
const char *stateText() { return "N.A"; }
bool isStarted() { return false; }
bool isConnected() { return false; }
bool disconnectAndForget() { return false; }
void moveMouse(int8_t, int8_t, int8_t, int8_t) {}
void clickMouse(uint8_t) {}
void typeChar(char) {}
} // namespace ble_hid_helper

#endif
