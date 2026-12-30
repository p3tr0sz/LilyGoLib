#include "polled_lora_radio.h"

bool PolledLoraRadio::begin(Doing what, bool has_begun)
{
    doing_ = has_begun ? what : Doing::Nothing;
    since_ms_ = now_();
    packet_has_begun_ = false;
    return has_begun;
}

bool PolledLoraRadio::start(const LoraSettings &settings)
{
    settings_ = settings;
    asked_at_ms_ = now_();
    if (chip_.set(settings) && begin(Doing::Listening, chip_.listen())) return true;
    chip_.put_back();
    doing_ = Doing::Nothing;
    return false;
}

void PolledLoraRadio::stop()
{
    if (is_on()) chip_.put_back();
    doing_ = Doing::Nothing;
}

void PolledLoraRadio::listen_again()
{
    if (begin(Doing::Listening, chip_.listen())) return;
    chip_.put_back();
    doing_ = Doing::Broken;
}

/* That it does not listen any more is more important than the event. */
LoraEvent PolledLoraRadio::listen_after(LoraEvent event)
{
    listen_again();
    return doing_ == Doing::Broken ? say_broken() : event;
}

LoraEvent PolledLoraRadio::say_broken()
{
    doing_ = Doing::Nothing;
    return LoraEvent::Broken;
}

LoraEvent PolledLoraRadio::break_off()
{
    chip_.put_back();
    return say_broken();
}

bool PolledLoraRadio::needs_settings_again() const
{
    return !packet_has_begun_ && (has_taken_longer_than(LONGEST_SILENCE_MS) || now_() - asked_at_ms_ > LONGEST_UNASKED_MS);
}

LoraEvent PolledLoraRadio::poll_listening(const LoraSigns &signs, LoraPacket &heard)
{
    if (signs.packet_ended) return listen_after(chip_.read(heard) ? LoraEvent::Heard : LoraEvent::Nothing);
    if (signs.packet_begins && !packet_has_begun_) {
        packet_has_begun_ = true;
        since_ms_ = now_();
    }
    if (needs_settings_again()) return chip_.set(settings_) ? listen_after(LoraEvent::Nothing) : break_off();
    /* A header whose packet never ends: the chip would say for ever that it is receiving. */
    if (packet_has_begun_ && has_taken_longer_than(LONGEST_PACKET_MS)) return listen_after(LoraEvent::Nothing);
    return LoraEvent::Nothing;
}

LoraEvent PolledLoraRadio::poll_looking(const LoraSigns &signs)
{
    if (signs.channel_busy) return listen_after(LoraEvent::ChannelBusy);
    if (signs.channel_seen) return listen_after(LoraEvent::ChannelFree);
    return has_taken_longer_than(LONGEST_LOOK_MS) ? listen_after(LoraEvent::ChannelBusy) : LoraEvent::Nothing;
}

LoraEvent PolledLoraRadio::poll_sending(const LoraSigns &signs)
{
    if (signs.sent) return listen_after(LoraEvent::Sent);
    return has_taken_longer_than(LONGEST_SENDING_MS) ? listen_after(LoraEvent::NotSent) : LoraEvent::Nothing;
}

LoraEvent PolledLoraRadio::poll(LoraPacket &heard)
{
    if (doing_ == Doing::Broken) return say_broken();
    if (doing_ == Doing::Nothing) return LoraEvent::Nothing;
    const std::optional<LoraSigns> signs = chip_.signs();
    if (!signs) return break_off();
    const LoraEvent event = doing_ == Doing::Listening ? poll_listening(*signs, heard)
                            : doing_ == Doing::LookingAtChannel ? poll_looking(*signs) : poll_sending(*signs);
    asked_at_ms_ = now_();
    return event;
}

bool PolledLoraRadio::is_receiving()
{
    if (doing_ != Doing::Listening) return false;
    const std::optional<LoraSigns> signs = chip_.signs();
    return signs && (signs->packet_begins || signs->packet_ended);
}

bool PolledLoraRadio::look_at_channel()
{
    if (!is_on()) return false;
    if (begin(Doing::LookingAtChannel, chip_.look_at_channel())) return true;
    listen_again();
    return false;
}

bool PolledLoraRadio::send(const uint8_t *bytes, size_t length)
{
    if (!is_on() || length == 0 || length > LONGEST_LORA_PACKET) return false;
    if (begin(Doing::Sending, chip_.send(bytes, length))) return true;
    listen_again();
    return false;
}
