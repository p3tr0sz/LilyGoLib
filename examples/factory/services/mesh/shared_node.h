/**
 * @file  shared_node.h
 * @brief The one node of this watch, for everybody who wants it: a person in the app, and while that is closed "Keep listening" and the
 *        link to a phone. The node goes on when the app opens or closes, and ends when nobody wants it any more.
 *
 * The LoRa radio has one owner at a time. While the app is open that is the app, like any other, and nobody can take it. Otherwise
 * the node gives way at once to everybody who wants the radio, and goes on a while after it is free again.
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
struct SharedNodeParts {
    bool can_listen;                                    /* this board has a radio for it */
    PartHold &radio;                                    /* lets go with give_way() */
    const app_resource_t &radio_for_app;                /* the same part, as an app holds it */
    AppHeap &heap;
    MeshParts (*node)(const AppMemory &memory);
    NewTextNotice &notice;                              /* for who does not look at the app */
    void (*wait_ms)(uint32_t ms);                       /* only used while the watch sleeps */
    Clock now;
};

class SharedNode final : private NewTexts {
public:
    static constexpr uint32_t RESUMES_AFTER_MS = 2000;              /* whoever closes one app often opens another */
    static constexpr uint32_t TRY_AGAIN_MS = 10 * 60 * 1000;        /* a radio that does not answer holds up everybody for a second */
    static constexpr uint32_t FINISHES_WITHIN_MS = 10 * 1000;       /* four long texts on a free channel */
    static constexpr uint32_t LONGEST_WORK_ASLEEP_MS = 10 * 1000;   /* an alarm that is due meanwhile is as late */

    explicit SharedNode(const SharedNodeParts &parts);
    SharedNode(const SharedNode &) = delete;
    SharedNode &operator=(const SharedNode &) = delete;

    /* For the app: asks others to let go of the radio. true: there is a node until app_has_closed(), also when its radio does not
     * start or its history cannot be read. false: `error` says why not. */
    bool open_for_app(resource_error_t *error);
    void app_has_closed();                                          /* what still waits is sent, if that is possible soon */

    MeshSession &session() { return *session_; }                    /* only while it is open for the app */

    /* The link to a phone is switched on: while the watch is awake there is a node, unless somebody else has the radio. Nobody is asked
     * to let go of it for this. */
    void want_for_phone();
    void phone_has_gone();                                          /* as app_has_closed() */

    /* nullptr: there is no node now. It is another one when opened_count() has changed: ask for both each time. */
    MeshSession *session_for_phone() { return session_.get(); }
    uint32_t opened_count() const { return opened_count_; }

    NewTextsToAll &new_texts() { return new_texts_; }

    void poll();            /* every MeshSession::TICK_MS */
    void give_way();        /* somebody else wants the radio, now */
    void save();            /* the watch may go off */

    bool is_listening() const { return session_ && !session_->has_problem(); }

    /* A person wants it, and somebody else has the radio. */
    bool is_waiting_for_radio() const { return !session_ && is_wanted_without_app() && parts_.radio.is_held_by_another(); }

    /* It sends what is left, or listens in a moment, or as soon as the other one has done. A watch that fell asleep now would do
     * neither. */
    bool must_stay_awake() const { return sends_the_rest() || sends_for_phone() || is_about_to_listen(); }

    /* Also while the radio is broken: sleeps_on() tries it again. */
    bool is_needed_asleep() const { return session_ && keeps_listening(); }

    /* While the watch sleeps, after the radio has woken it: does what there is to do. false: there is something to show. */
    bool sleeps_on();

private:
    void heard(const Message &message, const NodeNames &from) override;
    void rest(uint32_t ms);
    bool is_resting() const { return parts_.now() - rests_since_ms_ < rest_ms_; }
    std::optional<Listening> chosen() const;
    bool keeps_listening() const { return chosen() == Listening::Always; }                     /* also while the watch sleeps */
    bool is_wanted_without_app() const { return is_wanted_for_phone_ || keeps_listening(); }
    bool sends_the_rest() const;        /* of what was written in the app or on the phone, whoever wants the node now */
    bool sends_for_phone() const;       /* while it is connected: nobody has left then */
    bool can_go_on_without_app() const { return session_->knows_history() && session_->knows_settings(); }
    bool is_about_to_listen() const;
    void look_up_what_was_chosen();
    void tick();
    void try_broken_radio_again();
    bool start(resource_error_t *error);
    void start_without_app();
    void close_unless_wanted();
    void close();

    const SharedNodeParts parts_;
    AppBuffers buffers_;
    NewTextsToAll new_texts_;
    const NewTextsToAll::Listener notice_listener_{ new_texts_, *this };
    std::unique_ptr<MeshSession> session_;                          /* uses buffers_ and new_texts_ */
    bool is_app_open_ = false, is_wanted_for_phone_ = false, is_radio_broken_ = false;
    uint32_t opened_count_ = 0;
    std::optional<Listening> chosen_;                               /* as far as it is known without a session */
    std::optional<uint32_t> looked_up_at_ms_;
    uint32_t rests_since_ms_, rest_ms_ = RESUMES_AFTER_MS;
    std::optional<uint32_t> left_at_ms_;                            /* by the app or the phone */
    std::optional<uint32_t> busy_since_ms_;                         /* nothing: it was at rest at the last tick */
};

}   // namespace mesh
