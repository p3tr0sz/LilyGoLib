/**
 * @file  polled_lora_radio_test.cpp
 * @brief What the radio does with what its chip notices, and with a chip that refuses or never answers.
 */
#include "fake_lora_chip.h"
#include "tools/host_test.h"

namespace {

constexpr LoraSettings SOME = { 869525, 250, 11, 5, 16, 0x2B, 22 };
constexpr uint8_t BYTES[256] = {};

struct Radio {
    Radio() { s_lora_test_ms = 0xFFFFFF00; }        /* shortly before the clock starts again at 0 */

    void start()
    {
        EXPECT_TRUE(radio.start(SOME));
        chip.log.clear();
    }
    LoraEvent poll() { return radio.poll(heard); }

    FakeLoraChip chip;
    PolledLoraRadio radio{ chip, lora_test_clock };
    LoraPacket heard = {};
};

LoraSigns ended() { return { true, true, false, false, false }; }

}   // namespace

TEST(lora_radio_listens_once_started_with_the_settings)
{
    Radio it;
    EXPECT_TRUE(it.radio.start(SOME));
    EXPECT_EQ(it.chip.log, "set listen ");
    EXPECT_EQ(it.chip.settings.frequency_khz, 869525u);
    EXPECT_TRUE(it.poll() == LoraEvent::Nothing);
}

TEST(lora_radio_that_refuses_is_put_back_and_off)
{
    for (const bool refuses_settings : { true, false }) {
        Radio it;
        (refuses_settings ? it.chip.can_set : it.chip.can_listen) = false;
        EXPECT_FALSE(it.radio.start(SOME));
        EXPECT_EQ(it.chip.log, refuses_settings ? "set back " : "set listen back ");
        EXPECT_FALSE(it.radio.send(BYTES, 1));
        EXPECT_FALSE(it.radio.look_at_channel());
    }
}

TEST(lora_radio_that_is_off_does_nothing)
{
    Radio it;
    it.chip.now = ended();
    EXPECT_TRUE(it.poll() == LoraEvent::Nothing);
    EXPECT_FALSE(it.radio.is_receiving());
    EXPECT_FALSE(it.radio.look_at_channel());
    EXPECT_FALSE(it.radio.send(BYTES, 1));
    it.radio.stop();
    EXPECT_EQ(it.chip.log, "");
}

TEST(lora_radio_stopped_twice_is_put_back_once_and_can_start_again)
{
    Radio it;
    it.start();
    it.radio.stop();
    it.radio.stop();
    EXPECT_EQ(it.chip.log, "back ");
    EXPECT_TRUE(it.radio.start(SOME));
}

TEST(lora_radio_hands_over_a_packet_and_listens_again)
{
    Radio it;
    it.start();
    it.chip.now = ended();
    EXPECT_TRUE(it.poll() == LoraEvent::Heard);
    EXPECT_EQ(it.heard.length, 1u);
    EXPECT_EQ(it.chip.log, "read listen ");
    EXPECT_TRUE(it.poll() == LoraEvent::Nothing);
}

TEST(lora_radio_drops_a_damaged_packet_and_listens_again)
{
    Radio it;
    it.start();
    it.chip.now = ended();
    it.chip.is_damaged = true;
    EXPECT_TRUE(it.poll() == LoraEvent::Nothing);
    EXPECT_EQ(it.chip.log, "read listen ");
}

TEST(lora_radio_is_receiving_from_the_header_to_the_end)
{
    Radio it;
    it.start();
    EXPECT_FALSE(it.radio.is_receiving());
    it.chip.now.packet_begins = true;
    EXPECT_TRUE(it.radio.is_receiving());
    it.chip.now = ended();
    EXPECT_TRUE(it.radio.is_receiving());
    it.poll();
    EXPECT_FALSE(it.radio.is_receiving());
}

TEST(lora_radio_gives_up_a_packet_that_never_ends)
{
    Radio it;
    it.start();
    s_lora_test_ms += 3600000;                          /* a long silence is no packet that hangs */
    it.chip.now.packet_begins = true;
    EXPECT_TRUE(it.poll() == LoraEvent::Nothing);
    s_lora_test_ms += PolledLoraRadio::LONGEST_PACKET_MS;
    it.poll();
    EXPECT_EQ(it.chip.log, "");
    s_lora_test_ms++;
    EXPECT_TRUE(it.poll() == LoraEvent::Nothing);
    EXPECT_EQ(it.chip.log, "listen ");
    EXPECT_FALSE(it.radio.is_receiving());
}

TEST(lora_radio_whose_chip_does_not_answer_is_broken)
{
    for (int doing = 0; doing < 3; doing++) {
        Radio it;
        it.start();
        if (doing == 1) it.radio.look_at_channel();
        if (doing == 2) it.radio.send(BYTES, 1);
        it.chip.log.clear();
        it.chip.answers = false;
        EXPECT_FALSE(it.radio.is_receiving());
        EXPECT_TRUE(it.poll() == LoraEvent::Broken);
        EXPECT_EQ(it.chip.log, "back ");
        EXPECT_TRUE(it.poll() == LoraEvent::Nothing);
    }
}

TEST(lora_radio_gets_its_settings_again_after_a_long_silence)
{
    Radio it;
    it.start();
    for (uint32_t passed = 0; passed < PolledLoraRadio::LONGEST_SILENCE_MS; passed += 1000) {
        s_lora_test_ms += 1000;
        it.poll();
    }
    EXPECT_EQ(it.chip.log, "");
    s_lora_test_ms += 1000;
    it.poll();
    EXPECT_EQ(it.chip.log, "set listen ");
    it.poll();
    EXPECT_EQ(it.chip.log, "set listen ");
}

TEST(lora_radio_gets_its_settings_again_when_the_board_has_slept)
{
    Radio it;
    it.start();
    s_lora_test_ms += PolledLoraRadio::LONGEST_UNASKED_MS + 1;
    it.chip.now = ended();
    EXPECT_TRUE(it.poll() == LoraEvent::Heard);         /* what was heard before that is not lost */
    it.chip.log.clear();
    s_lora_test_ms += PolledLoraRadio::LONGEST_UNASKED_MS + 1;
    it.chip.can_set = false;
    EXPECT_TRUE(it.poll() == LoraEvent::Broken);
    EXPECT_EQ(it.chip.log, "set back ");
}

TEST(lora_radio_says_whether_the_channel_is_free)
{
    for (const bool is_busy : { false, true }) {
        Radio it;
        it.start();
        EXPECT_TRUE(it.radio.look_at_channel());
        EXPECT_TRUE(it.poll() == LoraEvent::Nothing);
        it.chip.now.channel_seen = true;
        it.chip.now.channel_busy = is_busy;
        EXPECT_TRUE(it.poll() == (is_busy ? LoraEvent::ChannelBusy : LoraEvent::ChannelFree));
        EXPECT_EQ(it.chip.log, "look listen ");
    }
}

TEST(lora_radio_takes_a_look_that_never_ends_for_a_busy_channel)
{
    Radio it;
    it.start();
    it.radio.look_at_channel();
    s_lora_test_ms += PolledLoraRadio::LONGEST_LOOK_MS + 1;
    EXPECT_TRUE(it.poll() == LoraEvent::ChannelBusy);
    EXPECT_EQ(it.chip.log, "look listen ");
}

TEST(lora_radio_sends_and_listens_again)
{
    Radio it;
    it.start();
    EXPECT_TRUE(it.radio.send(BYTES, 255));
    s_lora_test_ms += PolledLoraRadio::LONGEST_SENDING_MS;
    EXPECT_TRUE(it.poll() == LoraEvent::Nothing);
    it.chip.now.sent = true;
    EXPECT_TRUE(it.poll() == LoraEvent::Sent);
    EXPECT_EQ(it.chip.log, "send255 listen ");
}

TEST(lora_radio_gives_up_sending_that_never_ends)
{
    Radio it;
    it.start();
    it.radio.send(BYTES, 1);
    s_lora_test_ms += PolledLoraRadio::LONGEST_SENDING_MS + 1;
    EXPECT_TRUE(it.poll() == LoraEvent::NotSent);
    EXPECT_EQ(it.chip.log, "send1 listen ");
}

TEST(lora_radio_sends_no_packet_that_is_empty_or_too_long)
{
    Radio it;
    it.start();
    EXPECT_FALSE(it.radio.send(BYTES, 0));
    EXPECT_FALSE(it.radio.send(BYTES, 256));
    EXPECT_EQ(it.chip.log, "");
}

TEST(lora_radio_listens_again_when_the_chip_refuses_to_send_or_look)
{
    Radio it;
    it.start();
    it.chip.can_send = it.chip.can_look = false;
    EXPECT_FALSE(it.radio.send(BYTES, 1));
    EXPECT_FALSE(it.radio.look_at_channel());
    EXPECT_EQ(it.chip.log, "send1 listen look listen ");
    it.chip.now = ended();
    EXPECT_TRUE(it.poll() == LoraEvent::Heard);
}

TEST(lora_radio_that_does_not_listen_any_more_says_so_once_and_is_off)
{
    Radio it;
    it.start();
    it.radio.send(BYTES, 1);
    it.chip.can_listen = false;
    it.chip.now.sent = true;
    EXPECT_TRUE(it.poll() == LoraEvent::Broken);
    EXPECT_EQ(it.chip.log, "send1 listen back ");
    EXPECT_TRUE(it.poll() == LoraEvent::Nothing);
    EXPECT_FALSE(it.radio.send(BYTES, 1));
}

TEST(lora_radio_that_refuses_to_send_and_then_to_listen_says_so_at_the_next_poll)
{
    Radio it;
    it.start();
    it.chip.can_send = it.chip.can_listen = false;
    EXPECT_FALSE(it.radio.send(BYTES, 1));
    EXPECT_EQ(it.chip.log, "send1 listen back ");
    EXPECT_FALSE(it.radio.look_at_channel());
    EXPECT_TRUE(it.poll() == LoraEvent::Broken);
    EXPECT_TRUE(it.poll() == LoraEvent::Nothing);
    it.radio.stop();
    EXPECT_EQ(it.chip.log, "send1 listen back ");
}
