#include "power.h"

#include <atomic>

namespace {

std::atomic<unsigned> s_holders { 0 };

}   // namespace

PowerStaysOn::PowerStaysOn()
{
    s_holders++;
}

PowerStaysOn::~PowerStaysOn()
{
    s_holders--;
}

bool power_may_go_off()
{
    return s_holders == 0;
}
