#include "closing_reserve.h"

#include <utility>

bool ClosingReserve::take()
{
    if (!block_) block_ = heap_.take(BYTES, MemoryKind::Large);
    return block_ != nullptr;
}

void ClosingReserve::release()
{
    if (block_) heap_.give_back(std::exchange(block_, nullptr));
}
