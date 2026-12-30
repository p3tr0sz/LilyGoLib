/**
 * @file  part_hold.h
 * @brief The hold of an owner that is not an app, such as the web desktop, on a one-owner part.
 *
 *   static void stop_playing(void);              // stops the music, then s_speaker.give_back()
 *   static PartHold s_speaker(speaker_part, "the web desktop", stop_playing);
 *
 * `let_go` runs when an app wants the part (owner_claim.h). It gives the hold back when the part is really
 * free; if it does not, the app is refused and told who holds the part. UI thread.
 */
#pragma once

#include "one_owner_part.h"

class PartHold {
public:
    PartHold(OneOwnerPart &part, const char *owner, void (*let_go)(void));
    PartHold(const PartHold &) = delete;
    PartHold &operator=(const PartHold &) = delete;

    /* true: held, also when it was already. false: `error` says why, and nothing changed. */
    bool take(resource_error_t *error);

    /* The same, but another holder that could let go is not asked to. For work that can wait. */
    bool take_if_free(resource_error_t *error);
    bool is_held_by_another() const { return part_.owner.holder && part_.owner.holder != &claim_; }

    /* Does nothing when it is not held. */
    void give_back();

    bool is_held() const { return is_held_; }
    const OneOwnerPart &part() const { return part_; }

private:
    const OneOwnerPart &part_;
    owner_claim_t claim_;
    app_resource_t resource_;
    bool is_held_ = false;
};
