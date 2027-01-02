#include "shared_node.h"

#include <new>

namespace mesh {

static constexpr auto BUFFERS = declared_buffers(NODES, MESSAGES);

SharedNode::SharedNode(const SharedNodeParts &parts) : parts_(parts), buffers_(parts.heap), rests_since_ms_(parts.now()) {}

void SharedNode::rest(uint32_t ms)
{
    rests_since_ms_ = parts_.now();
    rest_ms_ = ms;
}

/* A session whose settings could not be read does not know it. */
std::optional<Listening> SharedNode::chosen() const
{
    const std::optional<Listening> in_session = session_ ? session_->known_listening() : std::nullopt;
    return in_session ? in_session : chosen_;
}

/* The app has its own way to tell, as long as it is open. */
void SharedNode::heard(const Message &message, const NodeNames &from)
{
    if (!is_app_open_ && is_wanted_without_app()) parts_.notice.heard(message, from);
}

/* ---- for the app ---- */

/* The part changes hands while the radio goes on: nobody else can come between. */
bool SharedNode::open_for_app(resource_error_t *error)
{
    parts_.radio.give_back();
    if (!parts_.radio_for_app.acquire(&parts_.radio_for_app, error)) {
        close();
        return false;
    }
    if (session_) {
        if (session_->has_problem()) session_->start_radio();
    } else if (!start(error)) {
        parts_.radio_for_app.release(&parts_.radio_for_app);
        return false;
    }
    is_app_open_ = true;
    return true;
}

/* A radio that is broken is started anew soon, and files that could not be read are read again. */
void SharedNode::app_has_closed()
{
    is_app_open_ = is_radio_broken_ = false;
    parts_.radio_for_app.release(&parts_.radio_for_app);
    if (session_->has_problem() || !can_go_on_without_app() || !parts_.radio.take_if_free(nullptr)) return close();
    session_->save();
    left_at_ms_ = parts_.now();
    close_unless_wanted();
}

bool SharedNode::sends_the_rest() const
{
    return session_ && !is_app_open_ && !session_->is_at_rest() && left_at_ms_
           && parts_.now() - *left_at_ms_ < FINISHES_WITHIN_MS;
}

/* What was written since the last tick has all the time. */
bool SharedNode::sends_for_phone() const
{
    return session_ && is_wanted_for_phone_ && !session_->is_at_rest()
           && (!busy_since_ms_ || parts_.now() - *busy_since_ms_ < FINISHES_WITHIN_MS);
}

void SharedNode::close_unless_wanted()
{
    if (!is_wanted_without_app() && !sends_the_rest()) close();
}

/* ---- for a phone ---- */

void SharedNode::want_for_phone()
{
    is_wanted_for_phone_ = true;
}

void SharedNode::phone_has_gone()
{
    is_wanted_for_phone_ = false;
    if (!session_ || is_app_open_) return;
    left_at_ms_ = parts_.now();
    close_unless_wanted();
}

/* ---- without the app ---- */

void SharedNode::poll()
{
    parts_.notice.poll();
    if (session_) return tick();
    if (!parts_.can_listen) return;
    look_up_what_was_chosen();
    if (parts_.radio.is_held_by_another()) return rest(RESUMES_AFTER_MS);
    if (!is_resting() && is_wanted_without_app()) start_without_app();
}

void SharedNode::tick()
{
    session_->tick();
    if (session_->is_at_rest()) busy_since_ms_.reset();
    else if (!busy_since_ms_) busy_since_ms_ = parts_.now();
    if (is_app_open_) return;
    if (is_wanted_without_app()) return try_broken_radio_again();
    close_unless_wanted();
}

/* Also while another one has the radio: the desktop gives it back only when it knows that somebody waits for it. */
void SharedNode::look_up_what_was_chosen()
{
    if (chosen_ || (looked_up_at_ms_ && parts_.now() - *looked_up_at_ms_ < TRY_AGAIN_MS)) return;
    looked_up_at_ms_ = parts_.now();
    try {
        chosen_ = listening_in(parts_.node(buffers_).settings_file);
    } catch (const std::bad_alloc &) {
    }
}

bool SharedNode::is_about_to_listen() const
{
    if (!parts_.can_listen || session_) return false;
    if (!chosen_) return !looked_up_at_ms_;
    return keeps_listening() && (parts_.radio.is_held_by_another() || rest_ms_ == RESUMES_AFTER_MS);
}

/* The node stays as it is meanwhile, so this works in the sleep of the watch too, when there are no files. */
void SharedNode::try_broken_radio_again()
{
    if (!session_->has_problem()) return;
    if (is_radio_broken_ && is_resting()) return;
    const bool has_just_broken = !is_radio_broken_;
    is_radio_broken_ = has_just_broken || !session_->start_radio();
    rest(TRY_AGAIN_MS);
}

/* Without the history it would show and answer those who are ignored, and without the settings it would have another name. */
void SharedNode::start_without_app()
{
    if (!parts_.radio.take_if_free(nullptr)) return rest(RESUMES_AFTER_MS);
    if (start(nullptr) && can_go_on_without_app()) return;
    close();
    rest(TRY_AGAIN_MS);
}

/* ---- both ---- */

/* false: nothing of it is left. */
bool SharedNode::start(resource_error_t *error)
{
    if (const AppBuffer *const missing = buffers_.allocate(BUFFERS.data(), BUFFERS.size())) {
        resource_error_set(error, "Not enough memory for the %s (%u KB needed).", missing->name,
                           static_cast<unsigned>((missing->bytes + 1023) / 1024));
        return false;
    }
    try {
        MeshParts node = parts_.node(buffers_);
        node.new_texts = &new_texts_;
        session_ = std::make_unique<MeshSession>(node);
        session_->open();
        opened_count_++;
        return true;
    } catch (const std::bad_alloc &) {
        session_.reset();
        buffers_.free_all();
        resource_error_set(error, "Not enough memory for the mesh.");
        return false;
    }
}

void SharedNode::close()
{
    chosen_ = chosen();
    looked_up_at_ms_.reset();
    left_at_ms_.reset();
    busy_since_ms_.reset();
    session_.reset();
    buffers_.free_all();
    parts_.radio.give_back();
    is_radio_broken_ = false;
    rest(RESUMES_AFTER_MS);
}

/* The app has the radio as its own, so nobody asks for it then. */
void SharedNode::give_way()
{
    if (!is_app_open_) close();
}

void SharedNode::save()
{
    if (session_) session_->save();
}

/* What it has said and heard is saved when the watch is awake again. Something that is still to be sent after a long time waits for
 * the next packet: a channel that is busy for so long would empty the battery. */
bool SharedNode::sleeps_on()
{
    const uint32_t began_at_ms = parts_.now();
    while (is_listening() && parts_.now() - began_at_ms < LONGEST_WORK_ASLEEP_MS) {
        session_->tick_radio();
        if (parts_.notice.can_be_shown()) return false;
        if (session_->is_at_rest()) break;
        parts_.wait_ms(MeshSession::TICK_MS);
    }
    if (session_) try_broken_radio_again();
    return true;
}

}   // namespace mesh
