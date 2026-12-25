/**
 * @file  allocation_control.h
 * @brief For tests: no memory for `new`, and a count of what a piece of code allocates by any means. For as
 *        long as the object lives, and on every thread: use them while no other thread runs.
 */
#pragma once

#include <cstddef>

class NoMemory {
public:
    NoMemory();
    ~NoMemory();
};

/* Sees malloc() as well as new. */
class AllocationCount {
public:
    AllocationCount();
    size_t so_far() const;

private:
    size_t before_;
};
