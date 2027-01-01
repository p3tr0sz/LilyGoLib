#include "new_texts.h"

namespace mesh {

NewTextsToAll::Listener::Listener(NewTextsToAll &all, NewTexts &told) : all_(all), told_(told), next_(all.first_)
{
    all.first_ = this;
}

NewTextsToAll::Listener::~Listener()
{
    Listener **place = &all_.first_;
    while (*place != this) place = &(*place)->next_;
    *place = next_;
}

void NewTextsToAll::heard(const Message &message, const NodeNames &from)
{
    for (const Listener *listener = first_; listener; listener = listener->next_) listener->told_.heard(message, from);
}

}   // namespace mesh
