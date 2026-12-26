#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  station_rejoin_test.cpp
 * @brief Host tests for station_rejoin: boot rejoins; after a pause it rejoins only if the
 *        station was on a network, so a user's "Wi-Fi off" survives the pause.
 */
#include "tools/host_test.h"
#include "core/lifecycle/tests/lifecycle_fakes.h"

#include "core/lifecycle/resource_chain.h"
#include "core/lifecycle/resource_gate.h"
#include "services/wifi/station_rejoin.h"

static int s_joins;
static bool s_on_network;

static void fake_join(void)
{
    s_joins++;
}

static bool fake_on_network(void)
{
    return s_on_network;
}

struct rejoin_fake {
    station_rejoin_t rejoin;
    app_resource_t resource;

    rejoin_fake()
    {
        rejoin = STATION_REJOIN_INIT(fake_join, fake_on_network);
        resource = { "Wi-Fi rejoin", station_rejoin_acquire, station_rejoin_release, &rejoin };
        s_joins = 0;
        s_on_network = false;
    }

    bool acquire() { return resource.acquire(&resource, nullptr); }
    void release() { resource.release(&resource); }
};

TEST(the_first_acquire_rejoins_as_boot_always_has)
{
    rejoin_fake f;
    EXPECT_TRUE(f.acquire());
    EXPECT_EQ(s_joins, 1);
}

TEST(released_while_on_a_network_it_rejoins_next_time)
{
    rejoin_fake f;
    f.acquire();
    s_on_network = true;
    f.release();
    EXPECT_TRUE(f.acquire());
    EXPECT_EQ(s_joins, 2);
}

TEST(released_while_off_it_stays_off)
{
    rejoin_fake f;
    f.acquire();
    s_on_network = false;                    /* the user turned Wi-Fi off before the pause */
    f.release();
    EXPECT_TRUE(f.acquire());
    EXPECT_EQ(s_joins, 1);
}

TEST(each_release_decides_again)
{
    rejoin_fake f;
    f.acquire();
    f.release();                             /* off */
    f.acquire();
    s_on_network = true;                     /* turned back on during the next run */
    f.release();
    f.acquire();
    EXPECT_EQ(s_joins, 2);
    s_on_network = false;
    f.release();
    f.acquire();
    EXPECT_EQ(s_joins, 2);
}

/* The whole runner, as the Wi-Fi gate holds it: radio, rejoin, web link, up in that order. */
TEST(a_users_off_survives_a_hush_of_the_wifi_runner)
{
    rejoin_fake f;
    fake_resource_t radio, link;
    fake_init(&radio, "Radio");
    fake_init(&link, "Link");
    const app_resource_t *parts[] = { &radio.resource, &f.resource, &link.resource, nullptr };
    const app_resource_t runner = { "Wi-Fi", resource_chain_acquire, resource_chain_release, (void *)parts };
    resource_gate_t gate = RESOURCE_GATE_INIT(&runner);
    fake_calls_clear();
    resource_error_t error = {};

    EXPECT_TRUE(resource_gate_want(&gate, &error));             /* boot */
    EXPECT_EQ(s_joins, 1);
    s_on_network = true;
    EXPECT_TRUE(resource_gate_hush(&gate, "Bluetooth", &error));
    resource_gate_unhush(&gate, "Bluetooth");
    EXPECT_EQ(s_joins, 2);                                      /* it was on: back on the network */
    s_on_network = false;                                       /* quick settings: Wi-Fi off */
    EXPECT_TRUE(resource_gate_hush(&gate, "Bluetooth", &error));
    resource_gate_unhush(&gate, "Bluetooth");
    EXPECT_EQ(s_joins, 2);                                      /* still off */
    EXPECT_STREQ(fake_calls(), "+Radio +Link -Link -Radio +Radio +Link -Link -Radio +Radio +Link");
}

#endif /* LIFECYCLE_HOST_TEST */
