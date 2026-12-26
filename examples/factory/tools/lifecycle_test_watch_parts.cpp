#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_watch_parts.cpp
 * @brief Host tests for watch_parts: the names a person reads in a refusal, and the lists of the apps.
 */
#include "host_test.h"

#include "../lifecycle/watch_parts.h"

#include <vector>

namespace {

std::vector<const app_resource_t *> entries(const app_resource_t *const *list)
{
    std::vector<const app_resource_t *> found;
    while (*list) found.push_back(*list++);
    return found;
}

}  // namespace

TEST(watch_parts_have_the_names_a_person_knows)
{
    EXPECT_STREQ(microphone_part.counted.name, "Microphone");
    EXPECT_STREQ(speaker_part.counted.name, "Speaker");
    EXPECT_STREQ(lora_radio_part.counted.name, "LoRa radio");
}

/* Listening for show does not end a recording of the desktop, recording does. */
TEST(watch_parts_are_asked_for_as_each_kind_of_app_needs_them)
{
    using List = std::vector<const app_resource_t *>;
    EXPECT_TRUE(entries(listening_app_resources) == List({ &microphone_part.for_apps_if_free }));
    EXPECT_TRUE(entries(recording_app_resources) == List({ &microphone_part.for_apps, &speaker_part.for_apps }));
    EXPECT_TRUE(entries(fm_radio_app_resources) == List({ &microphone_part.for_apps_if_free, &speaker_part.for_apps }));
    EXPECT_TRUE(entries(speaker_app_resources) == List({ &speaker_part.for_apps }));
    EXPECT_TRUE(entries(lora_app_resources) == List({ &lora_radio_part.for_apps }));
}

#endif /* LIFECYCLE_HOST_TEST */
