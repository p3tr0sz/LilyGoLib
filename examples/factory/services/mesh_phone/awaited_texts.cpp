#include "awaited_texts.h"

#include <algorithm>

namespace mesh_phone {

static RoutingError error_of(mesh::WhyNotSent why)
{
    switch (why) {
    case mesh::WhyNotSent::RadioIsOff: return RoutingError::NoRadio;
    case mesh::WhyNotSent::HourIsUsed: return RoutingError::HasUsedItsTime;
    case mesh::WhyNotSent::Unknown: break;
    }
    return RoutingError::NobodyHeardIt;
}

std::optional<RoutingError> AwaitedTexts::fate_of(uint32_t id) const
{
    const mesh::Message *const message = node_.messages().find(node_.number(), id);
    if (message && message->delivery == mesh::Delivery::PassedOn) return RoutingError::None;
    if (message && message->delivery == mesh::Delivery::NotSent) return error_of(message->why_not_sent);
    return std::nullopt;
}

bool AwaitedTexts::is_free(const Awaited &place) const
{
    return !place.id || !node_.messages().find(node_.number(), place.id);
}

void AwaitedTexts::add(uint32_t id)
{
    const auto known = std::find_if(texts_.begin(), texts_.end(), [&](const Awaited &text) { return text.id == id; });
    const auto place = known != texts_.end() ? known
                                             : std::find_if(texts_.begin(), texts_.end(), [&](const Awaited &text) { return is_free(text); });
    if (place != texts_.end()) *place = { id, std::nullopt };
}

bool AwaitedTexts::has(uint32_t id) const
{
    return id && std::any_of(texts_.begin(), texts_.end(), [&](const Awaited &text) { return text.id == id; });
}

void AwaitedTexts::was_answered(uint32_t id)
{
    for (Awaited &text : texts_) {
        if (id && text.id == id) text.told = fate_of(id);
    }
}

std::optional<AwaitedTexts::Outcome> AwaitedTexts::next_outcome()
{
    for (Awaited &text : texts_) {
        const auto fate = text.id ? fate_of(text.id) : std::nullopt;
        if (!fate || fate == text.told) continue;
        text.told = fate;
        return Outcome{ text.id, *fate };
    }
    return std::nullopt;
}

}   // namespace mesh_phone
