#include "shared_stop_limit.h"

#include <algorithm>

using std::chrono::milliseconds;
using std::chrono::steady_clock;

static thread_local const SharedStopLimit *t_innermost = nullptr;

SharedStopLimit::SharedStopLimit(milliseconds limit)
    : outer_(t_innermost), end_(std::min(steady_clock::now() + limit, outer_ ? outer_->end_ : steady_clock::time_point::max()))
{
    t_innermost = this;
}

SharedStopLimit::~SharedStopLimit()
{
    t_innermost = outer_;
}

milliseconds SharedStopLimit::for_this_thread(milliseconds own)
{
    if (!t_innermost) return own;
    const auto left = std::chrono::duration_cast<milliseconds>(t_innermost->end_ - steady_clock::now());
    return std::max(std::min(own, left), milliseconds(0));
}
