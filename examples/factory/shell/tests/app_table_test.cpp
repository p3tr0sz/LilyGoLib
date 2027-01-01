#if defined(LIFECYCLE_HOST_TEST)
/* The app list against the table in app_table.h. Saved orders, face corners, the look of the list, which app
 * opens and what it may use depend on it, and a slip in it would otherwise pass every test.
 *
 * run_app_table_host_test.sh also builds it for two boards with every part, for the apps that the
 * simulator does not have. */
#include "app_table.h"
#include "core/app/app_past_names.h"
#include "core/app/memory_declaration.h"
#include "core/app/tests/app_fixture.h"
#include "services/mesh/mesh.h"
#include "shell/app_catalog.h"
#include "shell/tests/lvgl_stub/lvgl.h"
#include "tools/host_test.h"

#include <string>

extern const AppDescription *const APP_LIST[];
extern const size_t APP_LIST_SIZE;
extern const app_resource_t *const wifi_app_resources[];
extern const app_resource_t *const wifi_list_app_resources[];
extern const app_resource_t *const bluetooth_app_resources[];
extern const app_resource_t *const nfc_app_resources[];
extern const app_resource_t *const net_radio_app_resources[];
extern const app_resource_t *const listening_app_resources[];
extern const app_resource_t *const recording_app_resources[];
extern const app_resource_t *const fm_radio_app_resources[];
extern const app_resource_t *const speaker_app_resources[];
extern const app_resource_t *const lora_app_resources[];
extern const char *s_opened_old_app;            /* tools/old_app_stubs.sh */

#ifndef APP_TABLE_BOARD
#define APP_TABLE_BOARD SIM
#endif

namespace {

void fail(const Row &row, const std::string &found, const char *if_meant)
{
    host_test_fail(__FILE__, __LINE__, ("app '" + std::string(row.id) + "': " + found +
                                        ".\n         If this is meant, in shell/tests/app_table.h: " + if_meant).c_str());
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
    case Holds::WiFiWithoutBackgroundScans: return wifi_list_app_resources;
    case Holds::Bluetooth: return bluetooth_app_resources;
    case Holds::Nfc:       return nfc_app_resources;
    case Holds::Speaker:   return speaker_app_resources;
    case Holds::LoraRadio: return lora_app_resources;
    case Holds::MeshNode:  return mesh::node_app_resources;
    case Holds::WiFiAndSpeaker:             return net_radio_app_resources;
    case Holds::MicrophoneIfFree:           return listening_app_resources;
    case Holds::MicrophoneIfFreeAndSpeaker: return fm_radio_app_resources;
    case Holds::MicrophoneAndSpeaker:       return recording_app_resources;
    }
    return nullptr;
}

bool is_listed_without(const Needs &needs, Part missing)
{
    if (needs.is_there_without_it) return missing == needs.part;
    return needs.part == Part::None || missing != needs.part;
}

/* What an old app never asks for. */
class NoMemory final : public AppMemory {
public:
    void *buffer(size_t) const override { return nullptr; }
};
class NoCloser final : public AppCloser {
public:
    void close() override {}
};
const NoMemory NO_MEMORY;
NoCloser NO_CLOSER;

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
        fail({ APP_LIST[i]->id, "", Category::Tools, 0, NOTHING, Holds::None, {}, "", nullptr, "" }, "it has no row in the table",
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

TEST(app_table_has_the_summaries)
{
    for (const Row &row : TABLE) {
        const AppDescription *app = listed(row.id);
        if (!app || strcmp(app->summary, row.summary) == 0) continue;
        fail(row, std::string("its summary is '") + app->summary + "', in the table '" + row.summary + "'",
             "change the row. Help and the app list show it, on every board, so it has to be true for each of them");
    }
}

TEST(app_table_has_the_icons)
{
    for_each_built_in_app([](const Row &row, const AppDescription &app) {
        const char *const icon = static_cast<const lv_image_dsc_t *>(app.icon)->name;
        if (strcmp(icon, row.icon) == 0) return;
        fail(row, std::string("its icon is ") + icon + ", in the table " + row.icon, "change the row");
    });
}

/* An old app gets no page, and one in apps/<id>/ does. */
TEST(app_table_knows_which_apps_are_not_rewritten_yet)
{
    for (const Row &row : TABLE) {
        const AppDescription *app = listed(row.id);
        if (!app || (app->frame == AppFrame::OldApp) == (row.old_entry != nullptr)) continue;
        fail(row, row.old_entry ? "it is not opened as an old app" : "it is opened as an old app",
             "an app that moves to apps/<id>/ gets nullptr in place of its app_t");
    }
}

TEST(app_table_has_what_opens_an_old_app)
{
    for_each_built_in_app([](const Row &row, const AppDescription &app) {
        if (!row.old_entry || app.frame != AppFrame::OldApp) return;
        s_opened_old_app = "nothing";
        app.create({ NO_MEMORY, NO_CLOSER, NO_APPS }).screen->build(nullptr);
        if (strcmp(s_opened_old_app, row.old_entry) == 0) return;
        fail(row, std::string("it opens ") + s_opened_old_app + ", in the table " + row.old_entry, "change the row");
    });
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
             "change `holds` in the row. Without them the part is off, or somebody else uses it, while the app is open");
    });
}

/* Such an app would be on the list and refuse to open. Also of the apps that are left out of this build. */
TEST(app_list_declares_memory_without_a_mistake)
{
    for (size_t i = 0; i < APP_LIST_SIZE; i++) {
        const char *const mistake = memory_declaration_mistake(*APP_LIST[i]);
        if (!mistake) continue;
        host_test_fail(__FILE__, __LINE__, ("app '" + std::string(APP_LIST[i]->id) + "': " + mistake +
                                            " (core/app/memory_declaration.cpp)").c_str());
    }
}
#endif
