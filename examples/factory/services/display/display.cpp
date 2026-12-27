#include "display.h"

namespace {

unsigned s_holders = 0;

}   // namespace

ScreenStaysOn::ScreenStaysOn()
{
    s_holders++;
}

ScreenStaysOn::~ScreenStaysOn()
{
    s_holders--;
}

bool display_may_go_dark()
{
    return s_holders == 0;
}
