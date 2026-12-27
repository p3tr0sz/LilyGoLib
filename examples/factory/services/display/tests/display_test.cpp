#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  display_test.cpp
 * @brief Host tests for who keeps the display lit.
 */
#include "tools/host_test.h"

#include "services/display/display.h"

#include <memory>
#include <optional>
#include <stdexcept>
#include <type_traits>

TEST(display_may_go_dark_when_nobody_needs_it)
{
    EXPECT_TRUE(display_may_go_dark());
}

TEST(display_stays_lit_until_the_last_holder_is_gone_in_any_order)
{
    auto app = std::make_unique<ScreenStaysOn>(), message = std::make_unique<ScreenStaysOn>();
    EXPECT_FALSE(display_may_go_dark());
    message.reset();                                /* a message that closes over an app */
    EXPECT_FALSE(display_may_go_dark());
    message = std::make_unique<ScreenStaysOn>();
    app.reset();                                    /* the app closes below it */
    EXPECT_FALSE(display_may_go_dark());
    message.reset();
    EXPECT_TRUE(display_may_go_dark());
}

TEST(display_taken_again_by_the_same_owner_counts_once)
{
    std::optional<ScreenStaysOn> page;
    page.emplace();
    page.emplace();
    EXPECT_FALSE(display_may_go_dark());
    page.reset();
    page.reset();
    EXPECT_TRUE(display_may_go_dark());
}

TEST(display_is_given_back_when_building_the_owner_fails)
{
    struct Screen {
        ScreenStaysOn stays_on;
        Screen() { throw std::runtime_error("no memory"); }
    };
    bool has_failed = false;
    try {
        const Screen screen;
    } catch (const std::runtime_error &) {
        has_failed = true;
    }
    EXPECT_TRUE(has_failed);
    EXPECT_TRUE(display_may_go_dark());
}

static_assert(!std::is_copy_constructible_v<ScreenStaysOn> && !std::is_copy_assignable_v<ScreenStaysOn>,
              "a copy would give back what it never took");
#endif /* LIFECYCLE_HOST_TEST */
