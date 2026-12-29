/**
 * @file  sim_without_app.cpp
 * @brief Lets a test start the simulator as a watch that has no hardware for one app: compiled with SIM_WITHOUT_APP=steps_app
 *        and loaded into the unchanged binary, it makes the description of Steps say that the app is not available.
 *
 * macOS only: a description is constant data, whose pages are made writable before main() starts.
 */
#if defined(SIM_WITHOUT_APP) && defined(__APPLE__)
#include "core/app/app_description.h"

#include <stdint.h>
#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>

extern const AppDescription SIM_WITHOUT_APP;

__attribute__((constructor)) static void leave_out()
{
    const uintptr_t begin = reinterpret_cast<uintptr_t>(&SIM_WITHOUT_APP);
    const uintptr_t page = begin & ~static_cast<uintptr_t>(getpagesize() - 1);
    if (mprotect(reinterpret_cast<void *>(page), begin + sizeof(AppDescription) - page, PROT_READ | PROT_WRITE) != 0) {
        perror("sim_without_app");
        return;
    }
    const_cast<AppDescription &>(SIM_WITHOUT_APP).is_available = [] { return false; };
}
#endif
