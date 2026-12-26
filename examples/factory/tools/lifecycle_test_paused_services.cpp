#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  lifecycle_test_paused_services.cpp
 * @brief Host tests for paused_services with a table of fakes: the order whatever an app chooses, a refusal at every
 *        step, and lists that contradict themselves.
 */
#include "host_test.h"
#include "lifecycle_test_fakes.h"

#include "../lifecycle/paused_services.h"
#include "../lifecycle/resource_chain.h"

#include <string.h>
#include <string>

static fake_resource_t s_scans, s_audio, s_asked_web, s_web, s_asked_wifi, s_wifi, s_speaker, s_speaker_if_free, s_radio;

const ServicePause SERVICE_PAUSES[SERVICE_PAUSE_COUNT] = {
    { Service::BackgroundScans, "background_scans", nullptr, &s_scans.resource, {} },
    { Service::Audio, "audio", nullptr, &s_audio.resource, { &s_speaker.resource, &s_speaker_if_free.resource } },
    { Service::WebDesktop, "web_desktop", &s_asked_web.resource, &s_web.resource, {} },
    { Service::WiFi, "wifi", &s_asked_wifi.resource, &s_wifi.resource, { &s_radio.resource } },
};

namespace {

constexpr Services ALL = Service::WiFi | Service::WebDesktop | Service::Audio | Service::BackgroundScans;
constexpr PausedServices s_all(ALL);
constexpr PausedServices s_quiet_audio(Service::Audio);
constexpr PausedServices s_no_wifi(Service::WiFi);

struct Fakes {
    Fakes()
    {
        fake_init(&s_scans, "S");
        fake_init(&s_audio, "A");
        fake_init(&s_asked_web, "web?");
        fake_init(&s_web, "D");
        fake_init(&s_asked_wifi, "wifi?");
        fake_init(&s_wifi, "W");
        fake_init(&s_speaker, "speaker");
        fake_init(&s_speaker_if_free, "speaker_if_free");
        fake_init(&s_radio, "radio");
        fake_calls_clear();
    }

    bool open(const PausedServices &quiet) { return quiet.while_open.acquire(&quiet.while_open, &error); }
    void close(const PausedServices &quiet) { quiet.while_open.release(&quiet.while_open); }
    bool all_run() const { return s_scans.acquired + s_audio.acquired + s_web.acquired + s_wifi.acquired == 0; }

    resource_error_t error = {};
};

/* What was called after the two questions, which come first. */
const char *calls_after_the_questions()
{
    const std::string questions = "+web? -web? +wifi? -wifi?";
    const char *calls = fake_calls();
    const bool asked_first = strncmp(calls, questions.c_str(), questions.size()) == 0;
    EXPECT_TRUE(asked_first);
    return asked_first ? calls + questions.size() : calls;
}

const char *problem(const PausedServices &quiet, const fake_resource_t &used)
{
    const app_resource_t *const list[] = { &quiet.while_open, &used.resource, nullptr };
    return paused_services_problem(list);
}

}  // namespace

TEST(paused_services_ask_first_pause_in_order_and_come_back_in_reverse)
{
    Fakes f;
    EXPECT_TRUE(f.open(s_all));
    EXPECT_STREQ(calls_after_the_questions(), " +S +A +D +W");
    fake_calls_clear();
    f.close(s_all);
    EXPECT_STREQ(fake_calls(), "-W -D -A -S");
}

/* Every choice of the four: exactly those pause, in the order of the table, and all come back. */
TEST(paused_services_leave_the_others_alone)
{
    for (unsigned bits = 0; bits < 16; bits++) {
        Fakes f;
        const PausedServices quiet{ Services(static_cast<uint8_t>(bits)) };
        EXPECT_TRUE(f.open(quiet));
        EXPECT_EQ(s_scans.acquired, (int)(bits & 1));
        EXPECT_EQ(s_audio.acquired, (int)(bits >> 1 & 1));
        EXPECT_EQ(s_web.acquired, (int)(bits >> 2 & 1));
        EXPECT_EQ(s_wifi.acquired, (int)(bits >> 3 & 1));
        f.close(quiet);
        EXPECT_TRUE(f.all_run());
    }
}

TEST(paused_services_that_must_not_pause_stop_nothing)
{
    for (fake_resource_t *question : { &s_asked_web, &s_asked_wifi }) {
        Fakes f;
        question->refuse = true;
        question->refusal = "Stop Wi-Fi Sniffer first.";
        EXPECT_FALSE(f.open(s_all));
        EXPECT_STREQ(f.error.message, "Stop Wi-Fi Sniffer first.");
        EXPECT_TRUE(std::string(fake_calls()).find("+S") == std::string::npos);
        EXPECT_TRUE(f.all_run());
    }
}

TEST(paused_services_that_do_not_stop_in_time_bring_the_others_back)
{
    fake_resource_t *const pauses[] = { &s_scans, &s_audio, &s_web, &s_wifi };
    const char *const calls[] = { " !S", " +S !A -S", " +S +A !D -A -S", " +S +A +D !W -D -A -S" };
    for (size_t i = 0; i < 4; i++) {
        Fakes f;
        pauses[i]->refuse = true;
        pauses[i]->refusal = "Try again.";
        EXPECT_FALSE(f.open(s_all));
        EXPECT_STREQ(f.error.message, "Try again.");
        EXPECT_STREQ(calls_after_the_questions(), calls[i]);
        EXPECT_TRUE(f.all_run());
    }
}

TEST(paused_services_come_back_after_the_rest_of_the_list)
{
    Fakes f;
    const app_resource_t *const list[] = { &s_quiet_audio.while_open, &s_radio.resource, nullptr };
    EXPECT_TRUE(resource_chain_acquire_list(list, &f.error));
    resource_chain_release_list(list);
    EXPECT_STREQ(fake_calls(), "+A +radio -radio -A");
}

TEST(paused_services_of_a_list_are_found)
{
    const app_resource_t *const quiet[] = { &s_quiet_audio.while_open, nullptr };
    const app_resource_t *const loud[] = { &s_speaker.resource, nullptr };
    const app_resource_t *const empty[] = { nullptr };
    EXPECT_TRUE(paused_services_of(quiet) == &s_quiet_audio);
    for (const app_resource_t *const *list : { loud, empty, (const app_resource_t *const *)nullptr }) {
        EXPECT_TRUE(paused_services_of(list) == nullptr);
        EXPECT_TRUE(paused_services_problem(list) == nullptr);
    }
}

TEST(an_app_that_pauses_what_it_uses_is_a_mistake)
{
    Fakes f;
    const char *const MISTAKE = "it pauses a service that it uses";
    EXPECT_STREQ(problem(s_quiet_audio, s_speaker), MISTAKE);
    EXPECT_STREQ(problem(s_quiet_audio, s_speaker_if_free), MISTAKE);
    EXPECT_STREQ(problem(s_no_wifi, s_radio), MISTAKE);
    EXPECT_TRUE(problem(s_quiet_audio, s_radio) == nullptr);
    EXPECT_TRUE(problem(s_no_wifi, s_speaker) == nullptr);
}

TEST(a_pause_that_is_not_first_is_a_mistake)
{
    const app_resource_t *const late[] = { &s_radio.resource, &s_quiet_audio.while_open, nullptr };
    const app_resource_t *const twice[] = { &s_quiet_audio.while_open, &s_no_wifi.while_open, nullptr };
    EXPECT_TRUE(paused_services_problem(late) != nullptr);
    EXPECT_TRUE(paused_services_problem(twice) != nullptr);
}

#endif /* LIFECYCLE_HOST_TEST */
