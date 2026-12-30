#include "background_mesh.h"

#include <new>

namespace mesh {

static constexpr auto BUFFERS = declared_buffers(NODES, MESSAGES);

BackgroundMesh::BackgroundMesh(const BackgroundParts &parts) : parts_(parts), buffers_(parts.heap), rests_since_ms_(parts.now()) {}

void BackgroundMesh::rest(uint32_t ms)
{
    rests_since_ms_ = parts_.now();
    rest_ms_ = ms;
}

void BackgroundMesh::poll()
{
    parts_.notice.poll();
    if (session_) {
        session_->tick();
        return try_broken_radio_again();
    }
    if (!parts_.can_listen) return;
    if (parts_.radio.is_held_by_another()) return wait_for_the_other_one();
    if (is_resting()) return;
    if (looked_up_ != LookedUp::Yes) {
        if (!look_up_whether_it_is_wanted()) return rest(TRY_AGAIN_MS);
        looked_up_ = LookedUp::Yes;
    }
    if (is_wanted_) open();
}

/* false: nobody can tell at the moment. */
bool BackgroundMesh::look_up_whether_it_is_wanted()
{
    try {
        const std::optional<Listening> listening = listening_in(parts_.node(buffers_).settings_file);
        if (listening) is_wanted_ = *listening == Listening::Always;
        return listening.has_value();
    } catch (const std::bad_alloc &) {
        return false;
    }
}

/* The desktop gives the radio back only when it knows that somebody waits for it. */
void BackgroundMesh::wait_for_the_other_one()
{
    if (looked_up_ != LookedUp::WhileHeldByAnother) look_up_whether_it_is_wanted();
    looked_up_ = LookedUp::WhileHeldByAnother;
    rest(RESUMES_AFTER_MS);
}

bool BackgroundMesh::is_about_to_listen() const
{
    if (!parts_.can_listen || session_) return false;
    if (parts_.radio.is_held_by_another()) return is_wanted_;
    return looked_up_ != LookedUp::Yes && rest_ms_ == RESUMES_AFTER_MS;
}

/* The node stays as it is meanwhile, so this works in the sleep of the watch too, when there are no files. */
void BackgroundMesh::try_broken_radio_again()
{
    if (!session_->has_problem()) return;
    if (is_radio_broken_ && is_resting()) return;
    const bool has_just_broken = !is_radio_broken_;
    is_radio_broken_ = has_just_broken || !session_->start_radio();
    rest(TRY_AGAIN_MS);
}

/* Without the history it would show and answer those who are ignored. */
void BackgroundMesh::open()
{
    resource_error_t why_not = {};
    if (!parts_.radio.take_if_free(&why_not)) return rest(RESUMES_AFTER_MS);
    try {
        if (!buffers_.allocate(BUFFERS.data(), BUFFERS.size())) {
            MeshParts node = parts_.node(buffers_);
            node.new_texts = &parts_.notice;
            session_ = std::make_unique<MeshSession>(node);
            session_->open();
        }
    } catch (const std::bad_alloc &) {
    }
    if (session_ && session_->knows_history()) return;
    close();
    rest(TRY_AGAIN_MS);
}

void BackgroundMesh::close()
{
    session_.reset();
    buffers_.free_all();
    parts_.radio.give_back();
    is_radio_broken_ = false;
}

void BackgroundMesh::give_way()
{
    close();
    looked_up_ = LookedUp::No;
    rest(RESUMES_AFTER_MS);
}

void BackgroundMesh::save()
{
    if (session_) session_->save();
}

/* What it has said and heard is saved when the watch is awake again. Something that is still to be sent after a long time waits for
 * the next packet: a channel that is busy for so long would empty the battery. */
bool BackgroundMesh::sleeps_on()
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
