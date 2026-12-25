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
extern "C" size_t __sanitizer_get_allocated_size(const volatile void *block);

/* Not thread_local: on macOS its first use in a thread allocates, which would call the hook again. */
static std::atomic<bool> s_refuse{false};
static std::atomic<size_t> s_left{0};              /* that still work while s_refuse is set */
static std::atomic<bool> s_threw{false};
static std::atomic<size_t> s_allocations{0};
static std::atomic<long long> s_held{0};           /* below 0 when more is freed than was allocated since */
static std::atomic<long long> s_most_held{0};

static void allocated(const volatile void *, size_t size)
{
    s_allocations++;
    s_held += (long long)size;
    if (s_held > s_most_held) s_most_held = s_held.load();
}

static void freed(const volatile void *block)
{
    if (block) s_held -= (long long)__sanitizer_get_allocated_size(block);
}

static void watch_allocations()
{
    static const int installed = __sanitizer_install_malloc_and_free_hooks(allocated, freed);
    if (!installed) abort();           /* a count that is always 0 would prove nothing */
}

NoMemory::NoMemory(size_t after)
{
    s_threw = false;
    s_left = after;
    s_refuse = true;
}
NoMemory::~NoMemory() { s_refuse = false; }
bool NoMemory::would_restart() const { return s_threw; }

AllocationCount::AllocationCount()
{
    watch_allocations();
    before_ = s_allocations;
}

size_t AllocationCount::so_far() const { return s_allocations - before_; }

PeakMemory::PeakMemory()
{
    watch_allocations();
    s_held = 0;
    s_most_held = 0;
}

size_t PeakMemory::so_far() const { return (size_t)s_most_held.load(); }

static void *allocate(size_t size)
{
    if (s_refuse) {
        if (s_left == 0) return nullptr;
        s_left--;
    }
    return malloc(size ? size : 1);
}

void *operator new(size_t size)
{
    if (void *const block = allocate(size)) return block;
    s_threw = true;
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
