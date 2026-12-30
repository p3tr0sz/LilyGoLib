#include "new_text_notice.h"

#include <cstdio>

namespace mesh {

void NewTextNotice::heard(const Message &message, const NodeNames &from)
{
    count_++;
    snprintf(from_, sizeof(from_), "%s", from.long_name);
    snprintf(text_, sizeof(text_), "%s", message.text);
}

bool NewTextNotice::can_be_shown() const
{
    if (!count_ || !parts_.is_there_room()) return false;
    return !has_failed_ || parts_.now() - failed_at_ms_ >= TRY_AGAIN_MS;
}

void NewTextNotice::poll()
{
    if (!can_be_shown()) return;
    char title[32], text[sizeof(from_) + sizeof(text_) + 2];
    snprintf(title, sizeof(title), "%u new messages", static_cast<unsigned>(count_));
    snprintf(text, sizeof(text), "%s: %s", from_, text_);
    has_failed_ = !(count_ == 1 ? parts_.show(from_, text_) : parts_.show(title, text));
    failed_at_ms_ = parts_.now();
    if (!has_failed_) count_ = 0;
}

}   // namespace mesh
