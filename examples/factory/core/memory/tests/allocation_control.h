/**
 * @file  allocation_control.h
 * @brief For tests: no memory for `new`, and a count and the peak of what a piece of code allocates by any
 *        means. For as long as the object lives, and on every thread: use them while no other thread runs.
 *
 * On the watch a `new` that throws with no memory left at all ends in a restart, whoever catches it: the
 * exception needs memory itself. Here it can be thrown and caught, so a test asks would_restart().
 */
#pragma once

#include <cstddef>

class NoMemory {
public:
    /* The first `after` allocations still work. */
    explicit NoMemory(size_t after = 0);
    ~NoMemory();
    /* A `new` has thrown since. */
    bool would_restart() const;
};

/* Sees malloc() as well as new. */
class AllocationCount {
public:
    AllocationCount();
    size_t so_far() const;

private:
    size_t before_;
};

/* The most bytes held at once, of what was allocated since; malloc() as well. Under the thread sanitizer it counts
 * nothing, so a limit checked there proves nothing. */
class PeakMemory {
public:
    PeakMemory();
    size_t so_far() const;
};
