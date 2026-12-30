#include "history.h"

#include "history_text.h"

#include <new>

namespace mesh {

History::History(const AppMemory &memory, const TextFile &file, Clock now)
    : node_places_(NODES, memory), message_places_(MESSAGES, memory), file_(file), now_(now), saved_at_ms_(now())
{
}

void History::load()
{
    try {
        std::string text;
        if (file_.read(text)) read_history(text, nodes, messages);
        is_known_ = true;
    } catch (const std::bad_alloc &) {
    }
}

void History::tick()
{
    if (has_news_ && now_() - saved_at_ms_ >= SAVED_EVERY_MS) save_now();
}

/* What could not be written is tried again with the next message. */
void History::save_now()
{
    saved_at_ms_ = now_();
    has_news_ = false;
    if (!is_known_) return;
    try {
        file_.write(history_text(nodes, messages));
    } catch (const std::bad_alloc &) {
    }
}

}   // namespace mesh
