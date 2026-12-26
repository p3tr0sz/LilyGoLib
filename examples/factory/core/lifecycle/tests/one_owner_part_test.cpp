#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  one_owner_part_test.cpp
 * @brief Host tests for one_owner_part, part_hold and watch_parts: an open app and the web desktop share the
 *        microphone, the speaker and the LoRa radio, one owner at a time.
 */
#include "tools/host_test.h"

#include "core/lifecycle/app_lease.h"
#include "core/lifecycle/part_hold.h"
#include "core/lifecycle/refusal_switch.h"
#include "core/lifecycle/watch_parts.h"

#include <string>

namespace {

int s_asked = 0;                         /* how often the desktop was asked to let go */
void keep(void) { s_asked++; }

struct Desk {
    Desk(OneOwnerPart &part, void (*let_go)(void)) : hold(part, "the web desktop", let_go)
    {
        s_asked = 0;
    }
    ~Desk() { hold.give_back(); }
    PartHold hold;
};

Desk *s_desk = nullptr;                  /* a let_go gets no argument */
void give_back(void)
{
    s_asked++;
    s_desk->hold.give_back();
}

/* A desktop that lets go when it is asked. */
struct WillingDesk : Desk {
    explicit WillingDesk(OneOwnerPart &part) : Desk(part, give_back) { s_desk = this; }
    ~WillingDesk() { s_desk = nullptr; }
};

/* The lease an open app has. */
struct OpenApp {
    explicit OpenApp(const app_resource_t *const *resources)
        : is_open(app_lease_acquire(&lease, resources, &error)) {}
    ~OpenApp() { app_lease_release(&lease); }
    app_lease_t lease = APP_LEASE_EMPTY;
    resource_error_t error = {};
    bool is_open;
};

int holders(const OneOwnerPart &part) { return resource_counter_holders(&part.counted); }

bool every_part_is_free(void)
{
    return holders(microphone_part) + holders(speaker_part) + holders(lora_radio_part) == 0 &&
           !microphone_part.owner.holder && !speaker_part.owner.holder && !lora_radio_part.owner.holder;
}

std::string names(const app_resource_t *const *list)
{
    std::string all;
    for (; *list; list++) all += std::string(all.empty() ? "" : ", ") + (*list)->name;
    return all;
}

}  // namespace

TEST(part_is_free_again_when_the_app_closes)
{
    {
        OpenApp app(recording_app_resources);
        EXPECT_TRUE(app.is_open);
        EXPECT_TRUE(microphone_part.is_held_by_app());
        EXPECT_TRUE(speaker_part.is_held_by_app());
        EXPECT_EQ(holders(lora_radio_part), 0);
    }
    EXPECT_TRUE(every_part_is_free());
}

TEST(desktop_is_refused_a_part_that_an_app_uses)
{
    OpenApp app(lora_app_resources);
    Desk desk(lora_radio_part, keep);
    resource_error_t error = {};
    EXPECT_FALSE(desk.hold.take(&error));
    EXPECT_FALSE(desk.hold.is_held());
    EXPECT_STREQ(error.message, "LoRa radio is in use by an app on the watch.");
    desk.hold.give_back();                                  /* nothing to give back */
    EXPECT_TRUE(lora_radio_part.is_held_by_app());
    EXPECT_EQ(holders(lora_radio_part), 1);
}

TEST(app_gets_the_part_after_the_desktop_has_let_go)
{
    WillingDesk desk(speaker_part);
    EXPECT_TRUE(desk.hold.take(nullptr));
    OpenApp app(speaker_app_resources);
    EXPECT_TRUE(app.is_open);
    EXPECT_EQ(s_asked, 1);
    EXPECT_FALSE(desk.hold.is_held());
    EXPECT_TRUE(speaker_part.is_held_by_app());
    EXPECT_FALSE(desk.hold.take(nullptr));                  /* not before the app has closed */
    app_lease_release(&app.lease);
    EXPECT_TRUE(desk.hold.take(nullptr));
}

TEST(app_is_refused_when_the_desktop_does_not_let_go)
{
    Desk desk(speaker_part, keep);
    EXPECT_TRUE(desk.hold.take(nullptr));
    OpenApp app(speaker_app_resources);
    EXPECT_FALSE(app.is_open);
    EXPECT_EQ(s_asked, 1);
    EXPECT_STREQ(app.error.message, "Speaker is in use by the web desktop.");
    EXPECT_TRUE(desk.hold.is_held());
}

TEST(desktop_that_takes_a_part_twice_holds_it_once)
{
    Desk desk(microphone_part, keep);
    EXPECT_TRUE(desk.hold.take(nullptr));
    EXPECT_TRUE(desk.hold.take(nullptr));
    EXPECT_EQ(holders(microphone_part), 1);
    desk.hold.give_back();
    EXPECT_TRUE(every_part_is_free());
    desk.hold.give_back();
    EXPECT_TRUE(every_part_is_free());
}

/* The user's decision: Mic does not end a recording of the web desktop, Recorder does. */
TEST(listening_app_does_not_disturb_a_recording)
{
    WillingDesk desk(microphone_part);
    EXPECT_TRUE(desk.hold.take(nullptr));
    {
        OpenApp mic(listening_app_resources);
        EXPECT_FALSE(mic.is_open);
        EXPECT_STREQ(mic.error.message, "Microphone is in use by the web desktop.");
    }
    EXPECT_EQ(s_asked, 0);
    EXPECT_TRUE(desk.hold.is_held());
    desk.hold.give_back();                                  /* the recording has ended */
    {
        OpenApp mic(listening_app_resources);
        EXPECT_TRUE(mic.is_open);
        EXPECT_FALSE(desk.hold.take(nullptr));
    }
    EXPECT_TRUE(desk.hold.take(nullptr));
    OpenApp recorder(recording_app_resources);
    EXPECT_TRUE(recorder.is_open);
    EXPECT_EQ(s_asked, 1);
}

/* Decided by the user too: FM Radio listens for a picture only, although it plays as well. */
TEST(fm_radio_does_not_disturb_a_recording)
{
    WillingDesk desk(microphone_part);
    EXPECT_TRUE(desk.hold.take(nullptr));
    {
        OpenApp radio(fm_radio_app_resources);
        EXPECT_FALSE(radio.is_open);
        EXPECT_STREQ(radio.error.message, "Microphone is in use by the web desktop.");
    }
    EXPECT_EQ(s_asked, 0);
    EXPECT_TRUE(desk.hold.is_held());
    EXPECT_EQ(holders(speaker_part), 0);
    desk.hold.give_back();                                  /* the recording has ended */
    OpenApp radio(fm_radio_app_resources);
    EXPECT_TRUE(radio.is_open);
}

TEST(fm_radio_stops_the_music)
{
    WillingDesk desk(speaker_part);
    EXPECT_TRUE(desk.hold.take(nullptr));
    OpenApp radio(fm_radio_app_resources);
    EXPECT_TRUE(radio.is_open);
    EXPECT_EQ(s_asked, 1);
}

TEST(first_part_goes_back_when_the_second_is_refused)
{
    Desk desk(speaker_part, keep);
    EXPECT_TRUE(desk.hold.take(nullptr));
    OpenApp recorder(recording_app_resources);
    EXPECT_FALSE(recorder.is_open);
    EXPECT_STREQ(recorder.error.message, "Speaker is in use by the web desktop.");
    EXPECT_EQ(holders(microphone_part), 0);
    EXPECT_TRUE(microphone_part.owner.holder == nullptr);
}

TEST(refused_part_is_not_held_by_anybody)
{
    refusal_switch_arm("Microphone");
    {
        OpenApp mic(listening_app_resources);
        EXPECT_FALSE(mic.is_open);
        EXPECT_STREQ(mic.error.message, "Microphone refused (simulator test).");
    }
    EXPECT_TRUE(every_part_is_free());
    OpenApp again(listening_app_resources);
    EXPECT_TRUE(again.is_open);
}

TEST(every_refusal_fits_and_names_the_part_and_its_owner)
{
    for (OneOwnerPart *part : { &microphone_part, &speaker_part, &lora_radio_part }) {
        const app_resource_t *const parts[] = { &part->for_apps, NULL };
        Desk desk(*part, keep);
        const std::string name = part->counted.name;
        {
            OpenApp app(parts);
            resource_error_t error = {};
            EXPECT_FALSE(desk.hold.take(&error));
            EXPECT_TRUE(error.message == name + " is in use by an app on the watch.");
        }
        EXPECT_TRUE(desk.hold.take(nullptr));
        OpenApp app(parts);
        EXPECT_TRUE(app.error.message == name + " is in use by the web desktop.");
    }
}

TEST(apps_declare_the_parts_they_use)
{
    EXPECT_TRUE(names(listening_app_resources) == "Microphone");
    EXPECT_TRUE(names(recording_app_resources) == "Microphone, Speaker");
    EXPECT_TRUE(names(fm_radio_app_resources) == "Microphone, Speaker");
    EXPECT_TRUE(names(speaker_app_resources) == "Speaker");
    EXPECT_TRUE(names(lora_app_resources) == "LoRa radio");
}

#endif /* LIFECYCLE_HOST_TEST */
