#if defined(LIFECYCLE_HOST_TEST)
/* The app list as it is, in the simulator's configuration: descriptions are real, app code is not. */
#include "core/app/app_past_names.h"
#include "shell/app_catalog.h"
#include "tools/host_test.h"

#include "core/app/tests/app_fixture.h"

#include <string>
#include <vector>

extern const AppDescription *const APP_LIST[];
extern const size_t APP_LIST_SIZE;

namespace {

std::vector<std::string> s_errors;

void remember_error(const char *line)
{
    s_errors.push_back(line);
}

/* The catalog is filled once per run, as on the watch. */
const AppRegistry &filled_catalog()
{
    if (app_catalog().count() == 0) app_catalog_fill(APP_LIST, APP_LIST_SIZE, remember_error);
    return app_catalog();
}

std::vector<std::string> errors_of_adding(const AppDescription &app)
{
    filled_catalog();
    s_errors.clear();
    const AppDescription *const one[] = { &app };
    app_catalog_fill(one, 1, remember_error);
    return s_errors;
}

bool has_text(const char *text)
{
    return text && text[0];
}

}   // namespace

TEST(app_list_fits_the_registry)
{
    EXPECT_TRUE(APP_LIST_SIZE > 0);
    EXPECT_TRUE(APP_LIST_SIZE <= AppRegistry::CAPACITY);
}

TEST(app_list_has_unique_ids_and_names)
{
    for (size_t a = 0; a < APP_LIST_SIZE; a++) {
        for (size_t b = a + 1; b < APP_LIST_SIZE; b++) {
            EXPECT_TRUE(strcmp(APP_LIST[a]->id, APP_LIST[b]->id) != 0);
            EXPECT_TRUE(strcmp(APP_LIST[a]->name, APP_LIST[b]->name) != 0);
            EXPECT_TRUE(app_text_hash(APP_LIST[a]->id) != app_text_hash(APP_LIST[b]->id));
        }
    }
}

TEST(app_list_has_every_field_filled_in_also_for_apps_left_out)
{
    for (size_t i = 0; i < APP_LIST_SIZE; i++) {
        const AppDescription &app = *APP_LIST[i];
        AppDescription as_if_built_in = fixture_app(app.id, app.name);
        AppRegistry registry;
        EXPECT_EQ(registry.add(as_if_built_in), AppRegistry::AddResult::Added);
        EXPECT_TRUE(has_text(app.summary));
        EXPECT_TRUE(has_text(app_category_name(app.category)));
        EXPECT_EQ(app.icon != nullptr, app.create != nullptr);
        EXPECT_TRUE(app.create || (app.is_available && !app.is_available()));
    }
}

TEST(app_list_fills_the_catalog_without_an_error)
{
    s_errors.clear();
    EXPECT_TRUE(filled_catalog().count() > 0);
    EXPECT_TRUE(s_errors.empty());
}

TEST(app_list_has_an_app_for_every_past_name)
{
    for (const char *name : { "BLE Scan", "Setting", "Clock Tools", "IMU", "Walkie", "LoRa", "SD Info" }) {
        const char *id = app_id_of_past_name(name);
        bool found = false;
        for (size_t i = 0; i < APP_LIST_SIZE; i++) found = found || strcmp(APP_LIST[i]->id, id) == 0;
        EXPECT_TRUE(found);
    }
}

TEST(catalog_finds_an_app_by_id_name_and_past_name)
{
    filled_catalog();
    const AppDescription *settings = app_catalog().find("settings");
    EXPECT_TRUE(settings != nullptr);
    EXPECT_TRUE(app_catalog_find("settings") == settings);
    EXPECT_TRUE(app_catalog_find("Settings") == settings);
    EXPECT_TRUE(app_catalog_find("Setting") == settings);
    EXPECT_TRUE(app_catalog_find(nullptr) == nullptr);
    EXPECT_TRUE(app_catalog_find("") == nullptr);
    EXPECT_TRUE(app_catalog_find("no-such-app") == nullptr);
}

TEST(crash_note_shows_the_name_for_an_id_and_for_what_older_firmware_stored)
{
    filled_catalog();
    EXPECT_STREQ(app_catalog_name("ble-scan"), "BLE Scanner");
    EXPECT_STREQ(app_catalog_name("BLE Scanner"), "BLE Scanner");
    EXPECT_STREQ(app_catalog_name("BLE Scan"), "BLE Scanner");
}

TEST(crash_note_of_an_unknown_app_shows_no_name)
{
    filled_catalog();
    EXPECT_STREQ(app_catalog_name("no-such-app"), "");
    EXPECT_STREQ(app_catalog_name("ble-sc"), "");
    EXPECT_STREQ(app_catalog_name(""), "");
    EXPECT_STREQ(app_catalog_name(nullptr), "");
}

TEST(catalog_reports_an_app_that_should_be_there_but_is_not)
{
    const AppDescription twice = fixture_app("settings");
    const std::vector<std::string> errors = errors_of_adding(twice);
    EXPECT_EQ(errors.size(), 1u);
    if (!errors.empty()) EXPECT_STREQ(errors[0].c_str(), "app 'settings' is missing: another app has the same id");
    AppDescription nameless = fixture_app(nullptr);
    EXPECT_EQ(errors_of_adding(nameless).size(), 1u);
}

TEST(catalog_is_silent_about_an_app_this_watch_cannot_have)
{
    AppDescription left_out = fixture_app("left-out");
    left_out.is_available = fixture_never_available;
    EXPECT_TRUE(errors_of_adding(left_out).empty());
}
#endif
