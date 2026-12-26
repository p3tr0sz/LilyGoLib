#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_owner_claim.cpp
 * @brief Host tests for owner_claim: one owner at a time of a counted resource; a holder that can
 *        let go is asked first.
 */
#include "host_test.h"
#include "lifecycle_test_fakes.h"

#include "../lifecycle/app_lease.h"
#include "../lifecycle/owner_claim.h"
#include "../lifecycle/resource_counter.h"

/* The web desktop's let_go: give back the lease it holds, as web_tool_nfc's reader_stop does. */
static app_lease_t *s_web_lease = nullptr;
static int s_let_go_calls = 0;

static void web_desktop_lets_go(void)
{
    s_let_go_calls++;
    if (s_web_lease) app_lease_release(s_web_lease);
}

static void web_desktop_keeps_it(void)
{
    s_let_go_calls++;
}

/* The shape of the NFC resource: a front-end ("F" in the call log) counted as "NFC", claimed by
 * the watch's apps (can't be asked to let go) and the web desktop (can). */
struct nfc_like {
    fake_resource_t front_end;
    resource_counter_t counter;
    app_resource_t counted;
    claimed_resource_t owner;
    owner_claim_t app_claim, web_claim;
    app_resource_t for_apps, for_web;
    const app_resource_t *apps[2], *web[2];

    nfc_like()
    {
        fake_init(&front_end, "F");
        counter.inner = &front_end.resource;   /* resource_counter_t is not assignable (atomic holders) */
        counter.holders = 0;
        counted = { "NFC", resource_counter_acquire, resource_counter_release, &counter };
        owner = { &counted, nullptr };
        app_claim = { &owner, "an app on the watch", nullptr };
        web_claim = { &owner, "the web desktop", web_desktop_lets_go };
        for_apps = { "NFC", owner_claim_acquire, owner_claim_release, &app_claim };
        for_web = { "NFC", owner_claim_acquire, owner_claim_release, &web_claim };
        apps[0] = &for_apps;
        apps[1] = nullptr;
        web[0] = &for_web;
        web[1] = nullptr;
        s_web_lease = nullptr;
        s_let_go_calls = 0;
        fake_calls_clear();
    }
};

TEST(first_owner_brings_the_resource_up)
{
    nfc_like f;
    resource_error_t error = {};
    EXPECT_TRUE(f.for_apps.acquire(&f.for_apps, &error));
    EXPECT_STREQ(fake_calls(), "+F");
    EXPECT_EQ(resource_counter_holders(&f.counted), 1);
    EXPECT_TRUE(f.owner.holder == &f.app_claim);
}

TEST(owner_takes_it_again_and_its_last_release_brings_it_down)
{
    nfc_like f;
    resource_error_t error = {};
    EXPECT_TRUE(f.for_apps.acquire(&f.for_apps, &error));
    EXPECT_TRUE(f.for_apps.acquire(&f.for_apps, &error));
    EXPECT_EQ(resource_counter_holders(&f.counted), 2);
    f.for_apps.release(&f.for_apps);
    EXPECT_STREQ(fake_calls(), "+F");
    EXPECT_TRUE(f.owner.holder == &f.app_claim);
    f.for_apps.release(&f.for_apps);
    EXPECT_STREQ(fake_calls(), "+F -F");
    EXPECT_TRUE(f.owner.holder == nullptr);
}

TEST(another_owner_is_refused_and_told_who_holds_it)
{
    nfc_like f;
    resource_error_t error = {};
    EXPECT_TRUE(f.for_apps.acquire(&f.for_apps, &error));
    EXPECT_FALSE(f.for_web.acquire(&f.for_web, &error));
    EXPECT_STREQ(error.message, "NFC is in use by an app on the watch.");
    EXPECT_EQ(resource_counter_holders(&f.counted), 1);
    EXPECT_TRUE(f.owner.holder == &f.app_claim);
    EXPECT_STREQ(fake_calls(), "+F");
}

TEST(holder_that_can_let_go_is_asked_first)
{
    nfc_like f;
    app_lease_t web = APP_LEASE_EMPTY, app = APP_LEASE_EMPTY;
    s_web_lease = &web;
    resource_error_t error = {};
    EXPECT_TRUE(app_lease_acquire(&web, f.web, &error));
    EXPECT_TRUE(app_lease_acquire(&app, f.apps, &error));
    EXPECT_EQ(s_let_go_calls, 1);
    EXPECT_FALSE(app_lease_holds(&web));
    EXPECT_TRUE(app_lease_holds(&app));
    EXPECT_TRUE(f.owner.holder == &f.app_claim);
    EXPECT_EQ(resource_counter_holders(&f.counted), 1);
    EXPECT_STREQ(fake_calls(), "+F -F +F");      /* down after the web desktop, up for the app */
    app_lease_release(&app);
    EXPECT_STREQ(fake_calls(), "+F -F +F -F");
}

TEST(holder_that_does_not_let_go_keeps_it)
{
    nfc_like f;
    f.web_claim.let_go = web_desktop_keeps_it;
    resource_error_t error = {};
    EXPECT_TRUE(f.for_web.acquire(&f.for_web, &error));
    EXPECT_FALSE(f.for_apps.acquire(&f.for_apps, &error));
    EXPECT_EQ(s_let_go_calls, 1);
    EXPECT_STREQ(error.message, "NFC is in use by the web desktop.");
    EXPECT_TRUE(f.owner.holder == &f.web_claim);
    EXPECT_STREQ(fake_calls(), "+F");
}

TEST(holder_that_cannot_be_asked_is_not_asked)
{
    nfc_like f;
    resource_error_t error = {};
    EXPECT_TRUE(f.for_apps.acquire(&f.for_apps, &error));
    EXPECT_TRUE(f.for_apps.acquire(&f.for_apps, &error));   /* its own second hold asks nobody */
    EXPECT_FALSE(f.for_web.acquire(&f.for_web, &error));
    EXPECT_EQ(s_let_go_calls, 0);
}

TEST(newcomer_that_takes_it_only_if_free_asks_nobody)
{
    nfc_like f;
    app_lease_t web = APP_LEASE_EMPTY;
    s_web_lease = &web;
    const app_resource_t if_free = { "NFC", owner_claim_acquire_if_free, owner_claim_release, &f.app_claim };
    resource_error_t error = {};
    EXPECT_TRUE(app_lease_acquire(&web, f.web, &error));
    EXPECT_FALSE(if_free.acquire(&if_free, &error));
    EXPECT_STREQ(error.message, "NFC is in use by the web desktop.");
    EXPECT_EQ(s_let_go_calls, 0);
    EXPECT_TRUE(app_lease_holds(&web));
    app_lease_release(&web);
    EXPECT_TRUE(if_free.acquire(&if_free, &error));         /* the holder was done by itself */
    EXPECT_TRUE(f.owner.holder == &f.app_claim);
    if_free.release(&if_free);
    EXPECT_TRUE(f.owner.holder == nullptr);
    EXPECT_STREQ(fake_calls(), "+F -F +F -F");
}

TEST(release_by_an_owner_without_the_resource_does_nothing)
{
    nfc_like f;
    resource_error_t error = {};
    EXPECT_TRUE(f.for_apps.acquire(&f.for_apps, &error));
    f.for_web.release(&f.for_web);
    EXPECT_EQ(resource_counter_holders(&f.counted), 1);
    EXPECT_TRUE(f.owner.holder == &f.app_claim);
    EXPECT_STREQ(fake_calls(), "+F");
}

TEST(failed_bring_up_leaves_no_owner)
{
    nfc_like f;
    f.front_end.refuse = true;
    f.front_end.refusal = "NFC refused (simulator test).";
    resource_error_t error = {};
    EXPECT_FALSE(f.for_apps.acquire(&f.for_apps, &error));
    EXPECT_STREQ(error.message, "NFC refused (simulator test).");
    EXPECT_TRUE(f.owner.holder == nullptr);
    EXPECT_EQ(resource_counter_holders(&f.counted), 0);
    f.front_end.refuse = false;
    EXPECT_TRUE(f.for_web.acquire(&f.for_web, &error));     /* nobody stands in the way */
    EXPECT_STREQ(fake_calls(), "!F +F");
}

TEST(free_for_another_owner_after_the_last_release)
{
    nfc_like f;
    resource_error_t error = {};
    EXPECT_TRUE(f.for_apps.acquire(&f.for_apps, &error));
    f.for_apps.release(&f.for_apps);
    EXPECT_TRUE(f.for_web.acquire(&f.for_web, &error));
    EXPECT_TRUE(f.owner.holder == &f.web_claim);
    EXPECT_EQ(s_let_go_calls, 0);
    EXPECT_STREQ(fake_calls(), "+F -F +F");
}

TEST(direct_holder_of_the_counted_resource_refuses_every_owner)
{
    nfc_like f;
    resource_error_t error = {};
    EXPECT_TRUE(f.counted.acquire(&f.counted, &error));     /* taken without a claim */
    EXPECT_FALSE(f.for_apps.acquire(&f.for_apps, &error));
    EXPECT_STREQ(error.message, "NFC is in use.");
    f.for_apps.release(&f.for_apps);                         /* not its to give back */
    EXPECT_EQ(resource_counter_holders(&f.counted), 1);
}

#endif /* LIFECYCLE_HOST_TEST */
