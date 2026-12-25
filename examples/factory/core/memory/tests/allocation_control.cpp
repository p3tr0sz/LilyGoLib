#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  allocation_control.cpp
 * @brief Replaces new and delete for the test program, and counts through the sanitizer's malloc hook
 *        (allocation_control.h).
 */
#include "allocation_control.h"

#include <atomic>
#include <cstdlib>
#include <new>

extern "C" int __sanitizer_install_malloc_and_free_hooks(void (*allocated)(const volatile void *, size_t),
                                                         void (*freed)(const volatile void *));

/* Not thread_local: on macOS its first use in a thread allocates, which would call the hook again. */
static std::atomic<bool> s_refuse{false};
static std::atomic<size_t> s_allocations{0};

static void allocated(const volatile void *, size_t) { s_allocations++; }
static void freed(const volatile void *) {}

NoMemory::NoMemory() { s_refuse = true; }
NoMemory::~NoMemory() { s_refuse = false; }

AllocationCount::AllocationCount()
{
    static const int installed = __sanitizer_install_malloc_and_free_hooks(allocated, freed);
    if (!installed) abort();           /* a count that is always 0 would prove nothing */
    before_ = s_allocations;
}

size_t AllocationCount::so_far() const { return s_allocations - before_; }

static void *allocate(size_t size) { return s_refuse ? nullptr : malloc(size ? size : 1); }

void *operator new(size_t size)
{
    if (void *const block = allocate(size)) return block;
    throw std::bad_alloc();
}
void *operator new[](size_t size) { return operator new(size); }
void *operator new(size_t size, const std::nothrow_t &) noexcept { return allocate(size); }
void *operator new[](size_t size, const std::nothrow_t &) noexcept { return allocate(size); }
void operator delete(void *block) noexcept { free(block); }
void operator delete[](void *block) noexcept { free(block); }
void operator delete(void *block, size_t) noexcept { free(block); }
void operator delete[](void *block, size_t) noexcept { free(block); }

#endif /* LIFECYCLE_HOST_TEST */
