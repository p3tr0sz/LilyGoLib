#if defined(LIFECYCLE_HOST_TEST)
/* Every app the firmware knows, written down a second time. Saved orders, face corners, the look of the
 * list and what an app may use depend on this, and a slip in it would otherwise pass every test. When one
 * of these tests fails, its message says what to do if the change was meant.
 *
 * run_app_table_host_test.sh also builds it for two boards with every part, for the apps that the
 * simulator does not have. */
#include "core/app/app_past_names.h"
#include "fake_board.h"
#include "shell/app_catalog.h"
#include "tools/host_test.h"

#include <string>
#include <vector>

extern const AppDescription *const APP_LIST[];
extern const size_t APP_LIST_SIZE;
extern const app_resource_t *const wifi_app_resources[];
extern const app_resource_t *const bluetooth_app_resources[];
extern const app_resource_t *const nfc_app_resources[];

#ifndef APP_TABLE_BOARD
#define APP_TABLE_BOARD SIM
#endif

namespace {

typedef AppCategory Category;

enum Boards { SIM = 1, WATCH = 2, PAGER = 4, EVERY = SIM | WATCH | PAGER };
enum class Holds { None, WiFi, Bluetooth, Nfc };        /* while it is open */

/* The part without which the app is not listed. The LED strip uses the pins of the LoRa radio, so that
 * app is only there when the radio is not. */
struct Needs {
    Part part;
    bool is_there_without_it = false;
};
const Needs NOTHING = { Part::None };
const Needs WITHOUT_LORA = { Part::LoraRadio, true };

struct Row {
    const char *id;
    const char *name;
    Category category;
    int boards;                                         /* the builds that have it */
    Needs needs;
    Holds holds;
    std::vector<const char *> past_names;
};

const std::vector<Row> TABLE = {
    { "ir-send", "IR Send", Category::IR, WATCH | PAGER, NOTHING, Holds::None, { "IR Send" } },
    { "ir-recorder", "IR Recorder", Category::IR, WATCH | PAGER, { Part::SdStorage }, Holds::None, { "IR Record", "IR Recorder" } },
    { "ir-player", "IR Player", Category::IR, WATCH | PAGER, { Part::SdStorage }, Holds::None, { "IR Play", "IR Player" } },
    { "nrf24", "NRF24", Category::RF, PAGER, NOTHING, Holds::None, { "NRF24" } },
    { "mi-light-bar", "Mi Light Bar", Category::Tools, PAGER, NOTHING, Holds::None, { "Mi Light Bar" } },
    { "fm-radio", "Radio", Category::Media, WATCH | PAGER, NOTHING, Holds::None, { "Radio" } },
    { "compass", "Compass", Category::Sensors, WATCH | PAGER, NOTHING, Holds::None, { "Compass" } },
    { "ble-scan", "BLE Scanner", Category::Bluetooth, EVERY, NOTHING, Holds::Bluetooth, { "BLE Scan", "BLE Scanner" } },
    { "ble-hid", "BLE HID", Category::Bluetooth, WATCH | PAGER, NOTHING, Holds::Bluetooth, { "BLE HID" } },
    { "trackball", "Trackball", Category::Tools, WATCH | PAGER, NOTHING, Holds::None, { "Trackball" } },
    { "nfc", "NFC", Category::NFC, EVERY, NOTHING, Holds::Nfc, { "NFC" } },
    { "pn532", "PN532", Category::NFC, WATCH | PAGER, { Part::NfcReader }, Holds::None, { "PN532" } },
    { "nfc-card", "NFC Card", Category::NFC, EVERY, NOTHING, Holds::Nfc, { "NFC Card" } },
    { "recorder", "Recorder", Category::Media, EVERY, NOTHING, Holds::None, { "Recorder" } },
    { "display-test", "Display Test", Category::Tools, EVERY, NOTHING, Holds::None, { "DisplayTest", "Display Test" } },
    { "i2c-scan", "I2C Scanner", Category::Tools, EVERY, NOTHING, Holds::None, { "I2C Scan", "I2C Scanner" } },
    { "stopwatch", "Stopwatch", Category::Clock, SIM | WATCH, NOTHING, Holds::None, { "Stopwatch" } },
    { "timer", "Timer", Category::Clock, SIM | WATCH, NOTHING, Holds::None, { "Timer" } },
    { "alarm", "Alarm", Category::Clock, SIM | WATCH, NOTHING, Holds::None, { "Alarm", "Clock Tools" } },
    { "clock-tools", "Clock Tools", Category::Clock, PAGER, NOTHING, Holds::None, {} },
    { "qr-code", "QR Code", Category::Tools, EVERY, NOTHING, Holds::None, { "QRCode", "QR Code" } },
    { "sd-card", "SD Card", Category::Tools, EVERY, { Part::SdStorage }, Holds::None, { "SD Info", "SD Card" } },
    { "files", "Files", Category::Tools, EVERY, { Part::SdStorage }, Holds::None, { "File Manager", "Files" } },
    { "usb-disk", "USB Disk", Category::USB, WATCH | PAGER, { Part::SdStorage }, Holds::None, { "USB Disk" } },
    { "bad-usb", "BadUSB", Category::USB, WATCH | PAGER, { Part::SdStorage }, Holds::None, { "BadUSB" } },
    { "settings", "Settings", Category::Tools, EVERY, NOTHING, Holds::None, { "Setting", "Settings" } },
    { "wifi", "WiFi", Category::WiFi, EVERY, NOTHING, Holds::WiFi, { "WiFi" } },
    { "wifi-analyzer", "WiFi Analyzer", Category::WiFi, EVERY, NOTHING, Holds::WiFi, { "WiFi Analyzer" } },
    { "wifi-tools", "WiFi Tools", Category::WiFi, EVERY, NOTHING, Holds::WiFi, { "WiFi Tools" } },
    { "terminal", "Terminal", Category::Tools, SIM | WATCH, NOTHING, Holds::None, { "Terminal" } },
    { "scripts", "Scripts", Category::Tools, SIM | WATCH, NOTHING, Holds::None, { "Scripts" } },
    { "automation", "Automation", Category::Tools, SIM | WATCH, NOTHING, Holds::None, { "Automation" } },
    { "authenticator", "Authenticator", Category::Tools, SIM | WATCH, NOTHING, Holds::None, { "Authenticator" } },
    { "wardrive", "Wardrive", Category::GNSS, SIM | WATCH, NOTHING, Holds::WiFi, { "Wardrive" } },
    { "help", "Help", Category::Tools, SIM | WATCH, NOTHING, Holds::None, { "Help" } },
    { "wifi-sniffer", "WiFi Sniffer", Category::Security, SIM | WATCH, NOTHING, Holds::WiFi, { "WiFi Sniffer" } },
    { "airspace", "Airspace", Category::Security, SIM | WATCH, NOTHING, Holds::WiFi, { "Airspace" } },
    { "sentinel", "Sentinel", Category::Security, SIM | WATCH, NOTHING, Holds::Bluetooth, { "Sentinel" } },
    { "presence", "Presence", Category::Security, SIM | WATCH, NOTHING, Holds::WiFi, { "Presence" } },
    { "fido2-key", "FIDO2 Key", Category::Security, SIM | WATCH, NOTHING, Holds::None, { "FIDO2 Key" } },
    { "evil-portal", "Evil Portal", Category::Security, SIM | WATCH, NOTHING, Holds::WiFi, { "Evil Portal" } },
    { "deauth-flood", "Deauth Flood", Category::Security, SIM | WATCH, NOTHING, Holds::WiFi, { "Deauth Flood" } },
    { "beacon-spam", "Beacon Spam", Category::Security, SIM | WATCH, NOTHING, Holds::WiFi, { "Beacon Spam" } },
    { "keyboard", "Keyboard", Category::Tools, WATCH | PAGER, { Part::Keyboard }, Holds::None, { "Keyboard" } },
    { "player", "Player", Category::Media, EVERY, NOTHING, Holds::None, { "Player" } },
    { "net-radio", "Net Radio", Category::Media, EVERY, NOTHING, Holds::WiFi, { "Net Radio" } },
    { "i2s-test", "I2S Test", Category::Media, WATCH | PAGER, NOTHING, Holds::None, { "I2S Test" } },
    { "music-eyes", "Music Eyes", Category::Media, EVERY, NOTHING, Holds::None, { "Music Eyes" } },
    { "nes", "NES", Category::Tools, PAGER, NOTHING, Holds::None, { "NES" } },
    { "led-strip", "LED Strip", Category::Tools, PAGER, WITHOUT_LORA, Holds::None, { "LED Strip" } },
    { "sub-ghz", "Sub-G", Category::RF, PAGER, { Part::LoraRadio }, Holds::None, { "Sub-G" } },
    { "lora-hub", "LoRa Hub", Category::RF, WATCH, { Part::LoraRadio }, Holds::None, { "LoRa", "LoRa Hub" } },
    { "lorawan", "LoRaWAN", Category::RF, WATCH, { Part::LoraRadio }, Holds::None, { "LoRaWAN" } },
    { "walkie-talkie", "Walkie Talkie", Category::RF, WATCH | PAGER, NOTHING, Holds::None, { "Walkie", "Walkie Talkie" } },
    { "gnss", "GNSS", Category::GNSS, EVERY, NOTHING, Holds::None, { "GNSS" } },
    { "track-log", "Track Log", Category::GNSS, EVERY, { Part::SdStorage }, Holds::None, { "Track Log" } },
    { "monitor", "Monitor", Category::Tools, EVERY, NOTHING, Holds::None, { "Monitor" } },
    { "vibration", "Vibration", Category::Tools, EVERY, { Part::VibrationMotor }, Holds::None, { "Vibration" } },
    { "ina219", "INA219", Category::Sensors, WATCH | PAGER, { Part::ExternalI2c }, Holds::None, { "INA219" } },
    { "thermal-camera", "Thermal", Category::Sensors, EVERY, { Part::ExternalI2c }, Holds::None, { "Thermal" } },
    { "max30102", "MAX30102", Category::Sensors, EVERY, { Part::PulseSensor }, Holds::None, { "MAX30102" } },
    { "power", "Power", Category::Tools, EVERY, NOTHING, Holds::None, { "Power" } },
    { "microphone", "Mic", Category::Media, EVERY, NOTHING, Holds::None, { "Mic" } },
    { "motion-sensor", "Sensor", Category::Sensors, EVERY, NOTHING, Holds::None, { "IMU", "Accel", "Sensor" } },
};

const char *const TABLE_FILE = "shell/tests/app_table_test.cpp";

void fail(const Row &row, const std::string &found, const char *if_meant)
{
    host_test_fail(TABLE_FILE, __LINE__,
                   ("app '" + std::string(row.id) + "': " + found + ".\n         If this is meant: " + if_meant).c_str());
}

const Row *row_of(const char *id)
{
    for (const Row &row : TABLE) {
        if (strcmp(row.id, id) == 0) return &row;
    }
    return nullptr;
}

const AppDescription *listed(const char *id)
{
    for (size_t i = 0; i < APP_LIST_SIZE; i++) {
        if (strcmp(APP_LIST[i]->id, id) == 0) return APP_LIST[i];
    }
    return nullptr;
}

const app_resource_t *const *resources_of(Holds holds)
{
    switch (holds) {
    case Holds::None:      return nullptr;
    case Holds::WiFi:      return wifi_app_resources;
    case Holds::Bluetooth: return bluetooth_app_resources;
    case Holds::Nfc:       return nfc_app_resources;
    }
    return nullptr;
}

bool is_listed_without(const Needs &needs, Part missing)
{
    if (needs.is_there_without_it) return missing == needs.part;
    return needs.part == Part::None || missing != needs.part;
}

/* The apps of this build, with their rows; what is wrong with the list itself is another test's. */
template <typename Check> void for_each_built_in_app(Check check)
{
    for (const Row &row : TABLE) {
        const AppDescription *app = listed(row.id);
        if (app && app->create) check(row, *app);
    }
}

}   // namespace

TEST(app_table_has_the_ids_of_the_app_list)
{
    for (const Row &row : TABLE) {
        if (listed(row.id)) continue;
        fail(row, "no app in apps/app_list.cpp has this id",
             "an app that is gone for good loses its row here. An id is NEVER changed, not even with the name: "
             "saved app orders and face corners hold it");
    }
    for (size_t i = 0; i < APP_LIST_SIZE; i++) {
        if (row_of(APP_LIST[i]->id)) continue;
        fail({ APP_LIST[i]->id, "", Category::Tools, 0, NOTHING, Holds::None, {} }, "it has no row in the table",
             "a new app gets a row here, at the same place as in apps/app_list.cpp");
    }
}

TEST(app_table_has_the_order_of_the_app_list)
{
    size_t next = 0;
    for (const Row &row : TABLE) {
        if (!listed(row.id)) continue;
        while (next < APP_LIST_SIZE && !row_of(APP_LIST[next]->id)) next++;
        const char *const found = APP_LIST[next++]->id;
        if (strcmp(found, row.id) == 0) continue;
        fail(row, std::string("apps/app_list.cpp has '") + found + "' in its place",
             "move the row here too. Everybody who never arranged the apps sees them in this order");
        return;             /* all the later ones would only repeat it */
    }
}

TEST(app_table_has_the_names_and_categories)
{
    for (const Row &row : TABLE) {
        const AppDescription *app = listed(row.id);
        if (!app) continue;
        if (strcmp(app->name, row.name) != 0) {
            fail(row, std::string("it is called '") + app->name + "', in the table '" + row.name + "'",
                 "change the name in the row; every board shows the same one. Id and past names stay");
        }
        if (app->category != row.category) {
            fail(row, std::string("its category is ") + app_category_name(app->category) + ", in the table " +
                 app_category_name(row.category), "change the row. The app moves to another group and gets its colour");
        }
    }
}

TEST(app_table_past_names_lead_to_their_app)
{
    for (const Row &row : TABLE) {
        for (const char *name : row.past_names) {
            const char *id = app_id_of_past_name(name);
            if (id && strcmp(id, row.id) == 0) continue;
            fail(row, std::string("its past name '") + name + "' leads to " + (id ? id : "no app"),
                 "it cannot be. Settings saved by older firmware hold a hash of this name, so its line in "
                 "core/app/app_past_names.cpp stays as it is for ever");
        }
    }
}

TEST(app_table_knows_which_build_has_which_app)
{
    for (const Row &row : TABLE) {
        const AppDescription *app = listed(row.id);
        const bool is_expected = (row.boards & APP_TABLE_BOARD) != 0;
        if (!app || (app->create != nullptr) == is_expected) continue;
        fail(row, is_expected ? "it is left out of a build that should have it" : "it is in a build that should not have it",
             "change the boards in the row");
    }
}

TEST(app_table_has_the_part_without_which_an_app_is_not_listed)
{
    const Part parts[] = { Part::None, Part::SdStorage, Part::ExternalI2c, Part::Keyboard, Part::LoraRadio,
                           Part::VibrationMotor, Part::NfcReader, Part::PulseSensor };
    for_each_built_in_app([&](const Row &row, const AppDescription &app) {
        bool is_as_expected = true;
        for (const Part missing : parts) {
            s_missing_part = missing;
            const bool is_there = !app.is_available || app.is_available();
            is_as_expected = is_as_expected && is_there == is_listed_without(row.needs, missing);
        }
        s_missing_part = Part::None;
        if (is_as_expected) return;
        fail(row, "it asks for another part of the board (is_available) than the table says",
             "change `needs` in the row. Without the condition the app is listed on a watch that cannot run it");
    });
}

TEST(app_table_has_what_an_app_holds_while_it_is_open)
{
    for_each_built_in_app([](const Row &row, const AppDescription &app) {
        if (app.resources == resources_of(row.holds)) return;
        fail(row, "its resources are not those of the table",
             "change `holds` in the row. Without them the radio is off, or taken away, while the app uses it");
    });
}
#endif
