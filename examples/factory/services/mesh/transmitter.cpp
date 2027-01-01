#include "transmitter.h"

#include "air_time.h"
#include "channel_wait.h"

namespace mesh {

bool Transmitter::add(const OutgoingPacket &packet)
{
    if (count_ == MOST) return false;
    queue_[(first_ + count_) % MOST] = { packet, now_() };
    count_++;
    if (count_ == 1) begin_next();
    return true;
}

bool Transmitter::has_time_to_spare(uint32_t parts) const
{
    return is_idle() && duty_cycle_.has_used_less(now_(), plan_.region.duty_cycle_percent, parts);
}

void Transmitter::begin_next()
{
    times_busy_ = 0;
    has_used_its_time_ = false;
    wait_again();
}

void Transmitter::wait_again()
{
    step_ = Step::Waiting;
    waits_since_ms_ = now_();
    wait_ms_ = wait_before_sending_ms(plan_.modem, times_busy_, random_());
}

bool Transmitter::hour_allows_first()
{
    return duty_cycle_.allows(now_(), air_time_ms(plan_.modem, first().packet.length), plan_.region.duty_cycle_percent);
}

Finished Transmitter::finish(bool was_sent, WhyNotSent why_not)
{
    const Finished finished = { first().packet.id, was_sent, why_not };
    first_ = (first_ + 1) % MOST;
    count_--;
    begin_next();
    return finished;
}

std::optional<Finished> Transmitter::give_up_one()
{
    if (is_idle()) return std::nullopt;
    return finish(false, WhyNotSent::RadioIsOff);
}

std::optional<Finished> Transmitter::drop(uint32_t id)
{
    if (is_idle() || is_on_air() || first().packet.id != id) return std::nullopt;
    return finish(false);
}

std::optional<Finished> Transmitter::tick()
{
    if (is_idle() || step_ != Step::Waiting) return std::nullopt;
    if (now_() - first().added_at_ms > LONGEST_WAIT_MS) return finish(false, hour_allows_first() ? WhyNotSent::Unknown : WhyNotSent::HourIsUsed);
    if (now_() - waits_since_ms_ < wait_ms_) return std::nullopt;
    has_used_its_time_ = !hour_allows_first();
    if (has_used_its_time_) return std::nullopt;
    if (!radio_.is_receiving() && radio_.look_at_channel()) {
        step_ = Step::Looking;
    } else {
        times_busy_++;
        wait_again();
    }
    return std::nullopt;
}

/* The time counts from the moment the radio was told to send: that it did not say when it was done does not mean it was silent. */
void Transmitter::send_first()
{
    const OutgoingPacket &packet = first().packet;
    if (!radio_.send(packet.bytes.data(), packet.length)) {
        times_busy_++;
        wait_again();
        return;
    }
    step_ = Step::OnAir;
    duty_cycle_.sent(now_(), air_time_ms(plan_.modem, packet.length));
}

std::optional<Finished> Transmitter::radio_said(LoraEvent event)
{
    if (step_ == Step::Looking && event == LoraEvent::ChannelFree) {
        send_first();
    } else if (step_ == Step::Looking && event == LoraEvent::ChannelBusy) {
        times_busy_++;
        wait_again();
    } else if (step_ == Step::OnAir && (event == LoraEvent::Sent || event == LoraEvent::NotSent)) {
        return finish(event == LoraEvent::Sent);
    }
    return std::nullopt;
}

}   // namespace mesh
