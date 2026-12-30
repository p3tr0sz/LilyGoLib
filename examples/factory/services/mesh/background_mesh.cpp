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
        if (!session_->has_problem()) return;
        close();
        return rest(TRY_AGAIN_MS);
    }
    if (!parts_.can_listen) return;
    if (parts_.radio.is_held_by_another()) {
        must_look_up_ = true;               /* that may be the app, where a person chooses */
        return rest(RESUMES_AFTER_MS);
    }
    if (parts_.now() - rests_since_ms_ < rest_ms_) return;
    if (must_look_up_) look_up_whether_it_is_wanted();
    if (is_wanted_ && !must_look_up_) open();
}

void BackgroundMesh::look_up_whether_it_is_wanted()
{
    try {
        is_wanted_ = listening_in(parts_.node(buffers_).settings_file) == Listening::Always;
        must_look_up_ = false;
    } catch (const std::bad_alloc &) {
        rest(TRY_AGAIN_MS);
    }
}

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
    if (is_listening()) return;
    close();
    rest(TRY_AGAIN_MS);
}

void BackgroundMesh::close()
{
    session_.reset();
    buffers_.free_all();
    parts_.radio.give_back();
}

void BackgroundMesh::give_way()
{
    close();
    must_look_up_ = true;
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
    return true;
}

}   // namespace mesh
