#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_app_resource.cpp
 * @brief Host tests for app_resource: the line that says why a resource could not be acquired.
 */
#include "host_test.h"

#include "../lifecycle/app_resource.h"

#include <string.h>
#include <string>

TEST(resource_error_says_what_it_was_given)
{
    resource_error_t error = {};
    resource_error_set(&error, "Not enough memory for %s (%d KB free).", "Bluetooth", 31);
    EXPECT_STREQ(error.message, "Not enough memory for Bluetooth (31 KB free).");
    resource_error_set(&error, "%s", "");
    EXPECT_STREQ(error.message, "");
}

TEST(resource_error_cuts_a_text_that_is_too_long)
{
    resource_error_t error = {};
    const std::string fits(sizeof(error.message) - 1, 'x');
    resource_error_set(&error, "%s", fits.c_str());
    EXPECT_STREQ(error.message, fits.c_str());
    resource_error_set(&error, "%s", (fits + "y").c_str());
    EXPECT_STREQ(error.message, fits.c_str());
}

TEST(resource_error_can_be_cleared)
{
    resource_error_t error = {};
    resource_error_set(&error, "busy");
    resource_error_clear(&error);
    EXPECT_STREQ(error.message, "");
}

/* For whoever does not want to know why. */
TEST(resource_error_that_nobody_asks_for_is_left_out)
{
    resource_error_set(nullptr, "%s", "busy");
    resource_error_clear(nullptr);
}

#endif /* LIFECYCLE_HOST_TEST */
