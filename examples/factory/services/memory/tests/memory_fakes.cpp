#if defined(LIFECYCLE_HOST_TEST)
/**
 * @file  memory_fakes.cpp
 * @brief The watch around memory tracking, for host tests (memory_fakes.h).
 */
#include "memory_fakes.h"

#include "services/memory/memory_platform.h"

static const char *s_flash_root = nullptr;
static FailureRing *s_ring = nullptr;

const char *hw_config_flash_root(void) { return s_flash_root; }
void memory_platform_watch_failures(FailureRing &ring) { s_ring = &ring; }

void memory_fakes_set_flash_root(const char *root) { s_flash_root = root; }
FailureRing *memory_fakes_ring() { return s_ring; }

#endif /* LIFECYCLE_HOST_TEST */
