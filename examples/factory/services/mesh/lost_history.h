/**
 * @file  lost_history.h
 * @brief "The history was lost and nobody was told": kept until a person was told, or the watch restarts.
 */
#pragma once

#include "services/kept_until_restart/kept_until_restart.h"

namespace mesh {

class LostHistory {
public:
    explicit LostHistory(KeptValues &kept);

    bool is_untold() const { return is_untold_; }
    void happened() { keep(true); }
    void was_told() { keep(false); }

private:
    void keep(bool is_untold);

    KeptValues &kept_;
    bool is_untold_;        /* right also when there was no memory to keep it */
};

}   // namespace mesh
