#include "history.h"

#include "history_text.h"

#include <new>

namespace mesh {

History::History(const AppMemory &memory, const TextFile &file, Clock now)
    : node_places_(NODES, memory), message_places_(MESSAGES, memory), file_(file), now_(now), saved_at_ms_(now())
{
}

bool History::load()
{
    try {
        std::string text;
        if (file_.read(text)) {
            read_history(text, nodes, messages);
            is_known_ = true;
        } else if (file_.exists()) {
            is_known_ = file_.set_aside();
            return false;
        } else {
            is_known_ = true;
        }
    } catch (const std::bad_alloc &) {
    }
    return is_known_;
}

void History::tick()
{
    if (has_new_message_ && now_() - saved_at_ms_ >= SAVED_EVERY_MS) save_now();
}

/* What could not be written is tried again with the next message, or at the end. */
bool History::save_now()
{
    saved_at_ms_ = now_();
    const bool has_news = has_new_message_ || has_new_node_;
    has_new_message_ = has_new_node_ = false;
    if (!is_known_) return false;
    if (!has_news) return true;
    has_new_node_ = true;
    try {
        has_new_node_ = !file_.write(history_text(nodes, messages));
    } catch (const std::bad_alloc &) {
    }
    return !has_new_node_;
}

}   // namespace mesh
