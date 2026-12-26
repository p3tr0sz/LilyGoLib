#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  app_code_test.cpp
 * @brief Host tests for AppCode: what the registry makes of an app that is in the build, and of one that is not.
 */
#include "tools/host_test.h"

#include "app_fixture.h"
#include "core/app/app_code.h"
#include "core/app/app_registry.h"

namespace {

constexpr char ICON = 0;

AppDescription app_with_code(const AppCode &code)
{
    AppDescription app = fixture_app("sample");
    app.create = code.create;
    app.icon = code.icon;
    app.is_available = code.is_available;
    return app;
}

AppRegistry::AddResult added(const AppCode &code)
{
    AppRegistry apps;
    const AppDescription app = app_with_code(code);
    return apps.add(app);
}

}   // namespace

TEST(app_in_this_build_is_always_there_unless_it_asks_for_hardware)
{
    constexpr AppCode always = in_this_build(fixture_create, &ICON);
    EXPECT_TRUE(always.is_available == nullptr);
    EXPECT_TRUE(added(always) == AppRegistry::AddResult::Added);
    EXPECT_TRUE(added(in_this_build(fixture_create, &ICON, fixture_never_available)) ==
                AppRegistry::AddResult::NotAvailable);
}

TEST(app_left_out_of_a_build_is_not_available_and_no_mistake)
{
    static_assert(LEFT_OUT.create == nullptr && LEFT_OUT.icon == nullptr);
    EXPECT_FALSE(LEFT_OUT.is_available());
    EXPECT_TRUE(added(LEFT_OUT) == AppRegistry::AddResult::NotAvailable);
}

#endif /* LIFECYCLE_HOST_TEST */
