/**
 * @file  sim_no_room.c
 * @brief Lets a test take away the simulator's room for one piece of work: malloc() of exactly the size written in
 *        the file named by SIM_NO_ROOM_FILE fails (tools/simulator_faults.mjs loads it into the unchanged binary).
 *
 * macOS only: the dynamic loader replaces malloc(). memory_has_room_for() asks for a block of the exact size.
 */
#if defined(SIM_NO_ROOM_LIBRARY) && defined(__APPLE__)
#include <fcntl.h>
#include <stdlib.h>
#include <unistd.h>

#define SMALLEST 16384          /* smaller ones are not asked about: they are far too many */

static size_t refused_size(void)
{
    char text[32] = "";
    const char *path = getenv("SIM_NO_ROOM_FILE");
    const int file = path ? open(path, O_RDONLY) : -1;
    if (file < 0) return 0;
    const ssize_t length = read(file, text, sizeof(text) - 1);
    close(file);
    return length > 0 ? strtoul(text, NULL, 10) : 0;
}

static void *limited_malloc(size_t size)
{
    return size >= SMALLEST && size == refused_size() ? NULL : malloc(size);
}

__attribute__((used)) static const struct { const void *with; const void *what; } interpose_malloc
    __attribute__((section("__DATA,__interpose"))) = { (const void *)limited_malloc, (const void *)malloc };
#endif
