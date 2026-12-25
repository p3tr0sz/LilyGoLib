#if defined(LIFECYCLE_HOST_TEST)
#include "shell/app_grid_label.h"
#include "tools/host_test.h"

#include "core/app/tests/app_fixture.h"

#include <ctype.h>
#include <string>

extern const AppDescription *const APP_LIST[];
extern const size_t APP_LIST_SIZE;

namespace {

int32_t ten_per_letter(const char *text)
{
    return (int32_t)strlen(text) * 10;
}

const char *label_in(int32_t cell_width, const AppDescription &app)
{
    return app_grid_label(app, cell_width, ten_per_letter);
}

/* The name with letters left out, beginning with one of its capitals: "WAN" for "LoRaWAN". */
bool is_shortening(const std::string &short_name, const std::string &name)
{
    if (short_name.empty() || short_name.size() >= name.size() || !isupper((unsigned char)short_name[0])) return false;
    size_t at = 0;
    for (char letter : short_name) {
        at = name.find(letter, at);
        if (at == std::string::npos) return false;
        at++;
    }
    return true;
}

}   // namespace

TEST(grid_shows_the_whole_name_when_it_fits_its_cell)
{
    const AppDescription app = fixture_app("walkie-talkie", "Walkie Talkie");
    EXPECT_STREQ(label_in(130, app), "Walkie Talkie");
    EXPECT_STREQ(label_in(500, app), "Walkie Talkie");
}

TEST(grid_shows_the_short_form_when_the_name_is_wider_than_its_cell)
{
    const AppDescription app = fixture_app("walkie-talkie", "Walkie Talkie");
    EXPECT_STREQ(label_in(129, app), "Walkie");
}

TEST(grid_shows_a_wide_name_without_a_short_form_as_it_is)
{
    const AppDescription app = fixture_app("no-short-form", "No Short Form");
    EXPECT_STREQ(label_in(60, app), "No Short Form");
}

TEST(grid_short_forms_are_shortenings_of_the_shown_name)
{
    size_t found = 0;
    for (size_t i = 0; i < APP_LIST_SIZE; i++) {
        const AppDescription &app = *APP_LIST[i];
        const char *short_name = app_short_name(app.id);
        if (!short_name) continue;
        found++;
        if (is_shortening(short_name, app.name)) continue;
        host_test_fail(__FILE__, __LINE__, (std::string("'") + short_name + "' is not a shortening of '" + app.name +
                       "': a short form is the shown name with letters left out (shell/app_grid_label.cpp)").c_str());
    }
    EXPECT_EQ(found, 11u);          /* all of them: one with an id that no app has is not found */
}

TEST(grid_short_forms_are_not_the_name_of_another_app)
{
    for (size_t a = 0; a < APP_LIST_SIZE; a++) {
        const char *short_name = app_short_name(APP_LIST[a]->id);
        for (size_t b = 0; short_name && b < APP_LIST_SIZE; b++) EXPECT_TRUE(strcmp(short_name, APP_LIST[b]->name) != 0);
    }
}
#endif
