/**
 * @file  part_hold.cpp
 * @brief The hold of an owner that is not an app (part_hold.h).
 */
#include "part_hold.h"

PartHold::PartHold(OneOwnerPart &part, const char *owner, void (*let_go)(void))
    : part_(part),
      claim_{ &part.owner, owner, let_go },
      resource_{ part.counted.name, owner_claim_acquire, owner_claim_release, &claim_ }
{
}

bool PartHold::take(resource_error_t *error)
{
    if (!is_held_) is_held_ = resource_.acquire(&resource_, error);
    return is_held_;
}

bool PartHold::take_if_free(resource_error_t *error)
{
    if (!is_held_) is_held_ = owner_claim_acquire_if_free(&resource_, error);
    return is_held_;
}

void PartHold::give_back()
{
    if (!is_held_) return;
    is_held_ = false;
    resource_.release(&resource_);
}
