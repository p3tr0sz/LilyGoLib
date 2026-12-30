#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  settings_text_test.cpp
 * @brief The names and the silence in their file, which a person may have edited on the card.
 */
#include "apps/mesh/application/settings_text.h"

#include "tools/host_test.h"

#include <initializer_list>

using namespace mesh;

TEST(mesh_names_text_is_what_the_file_holds)
{
    EXPECT_EQ(settings_text({ names_from("Anna's watch", "ANNA", 1), Presence::Announced }), "{\"silent\":false,\"long_name\":\"Anna's watch\",\"short_name\":\"ANNA\"}\n");
}

TEST(mesh_names_come_back_from_their_text)
{
    for (const char *name : { "Anna", "a \"b\" \\", "\\\"", "ż😀", "\"short_name\":\"X\"" }) {
        const NodeNames names = names_from(name, "a\"\\", 1);
        EXPECT_TRUE(settings_in_text(settings_text({ names, Presence::Silent }), 1).names == names);
    }
}

TEST(mesh_names_text_may_be_spaced_and_ordered_as_a_person_likes)
{
    EXPECT_TRUE(settings_in_text("{ \"short_name\" : \"AN\" ,\r\n \"long_name\" :\t\"Anna\" }", 1).names == names_from("Anna", "AN", 1));
}

TEST(mesh_names_that_are_missing_or_damaged_are_made_of_the_number)
{
    for (const char *text : { "", "{}", "\"long_name\"", "\"long_name\":", "\"long_name\":5", "\"long_name\":\"", "\"long_name\":\"Ann",
                              "\"long_name\":\"\\", "\"long_name\":\"\"" }) {
        EXPECT_TRUE(settings_in_text(text, 0xabcd).names == names_from("", "", 0xabcd));
    }
}

TEST(mesh_silence_comes_back_from_its_text)
{
    for (const Presence presence : { Presence::Announced, Presence::Silent }) {
        for (const char *name : { "\"silent\":true", "silent", "}" }) {
            const Settings settings = { names_from(name, "S", 1), presence };
            EXPECT_TRUE(settings_in_text(settings_text(settings), 1).presence == presence);
        }
    }
    EXPECT_TRUE(settings_in_text("{\"long_name\":\"silent\",\"short_name\":\"S\",\"silent\":true}\n", 1).presence == Presence::Silent);
    EXPECT_TRUE(settings_in_text("{ \"silent\" : true }", 1).presence == Presence::Silent);
    EXPECT_TRUE(settings_in_text("{ \"silent\" : false }", 1).presence == Presence::Announced);
    EXPECT_TRUE(settings_in_text("{}", 1).presence == Presence::Announced);
}

/* Wherever it was cut off. */
TEST(mesh_watch_is_silent_when_its_text_does_not_say_whether_it_was)
{
    const std::string text = settings_text({ names_from("Anna", "AN", 1), Presence::Silent });
    for (size_t length = 0; length < text.size(); length++) {
        EXPECT_TRUE(settings_in_text(text.substr(0, length), 1).presence == Presence::Silent);
    }
    EXPECT_TRUE(settings_in_text(std::string(40, '\0'), 1).presence == Presence::Silent);
    EXPECT_TRUE(settings_in_text("{\"long_name\":\"Anna\",\"sho", 1).presence == Presence::Silent);
}
#endif
