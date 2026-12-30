/**
 * @file  background_mesh.h
 * @brief Keeps this watch a node of the mesh while the app is closed, if a person wants that ("Keep listening").
 *
 * The LoRa radio has one owner at a time, and this one gives way to every other: to the Mesh app too, which is a node of its own
 * while it is open. What both know goes through the files of the node. A while after the radio is free again it goes on.
 *
 * UI thread only.
 */
#pragma once

#include "core/app/app_buffers.h"
#include "core/lifecycle/part_hold.h"
#include "mesh_session.h"
#include "new_text_notice.h"

#include <memory>

namespace mesh {

/* All of it outlives the node. */
struct BackgroundParts {
    bool can_listen;                                    /* this board has a radio for it */
    PartHold &radio;                                    /* lets go with give_way() */
    AppHeap &heap;
    MeshParts (*node)(const AppMemory &memory);         /* what the app gets as well */
    NewTextNotice &notice;
    void (*wait_ms)(uint32_t ms);                       /* only used while the watch sleeps */
    Clock now;
};

class BackgroundMesh final {
public:
    static constexpr uint32_t RESUMES_AFTER_MS = 2000;              /* whoever closes one app often opens another */
    static constexpr uint32_t TRY_AGAIN_MS = 10 * 60 * 1000;        /* a radio that does not answer holds up everybody for a second */
    static constexpr uint32_t LONGEST_WORK_ASLEEP_MS = 10 * 1000;    /* an alarm that is due meanwhile is as late */

    explicit BackgroundMesh(const BackgroundParts &parts);
    BackgroundMesh(const BackgroundMesh &) = delete;
    BackgroundMesh &operator=(const BackgroundMesh &) = delete;

    void poll();            /* every MeshSession::TICK_MS */
    void give_way();        /* somebody else wants the radio, now */
    void save();            /* the watch may go off */

    bool is_listening() const { return session_ && !session_->has_problem(); }

    /* A person wants it, and somebody else has the radio. */
    bool is_waiting_for_radio() const { return !session_ && is_wanted_ && parts_.radio.is_held_by_another(); }

    /* While the watch sleeps, after the radio has woken it: does what there is to do. false: there is something to show. */
    bool sleeps_on();

private:
    void rest(uint32_t ms);
    void look_up_whether_it_is_wanted();
    void open();
    void close();

    const BackgroundParts parts_;
    AppBuffers buffers_;
    std::unique_ptr<MeshSession> session_;      /* while it listens. It uses buffers_ */
    bool is_wanted_ = false, must_look_up_ = true;
    uint32_t rests_since_ms_, rest_ms_ = RESUMES_AFTER_MS;
};

}   // namespace mesh
