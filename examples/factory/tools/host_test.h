/**
 * @file  host_test.h
 * @brief A tiny test runner for host builds of pure firmware blocks (no ESP-IDF, Arduino or LVGL).
 *
 * TEST(name) { ... } registers a test; EXPECT_* record a failed check with file:line and keep
 * going; host_test_run_all() runs every test and returns the process exit code (1 on any failure).
 * A test that hangs ends the program after a time limit: it is the one after the last line printed.
 * Used by tools/run_lifecycle_host_test.sh.
 */
#pragma once

#include <stdio.h>
#include <string.h>
#include <unistd.h>

typedef void (*host_test_fn)(void);

struct host_test_case {
    const char *name;
    host_test_fn fn;
    host_test_case *next;
};

/* One registry for the whole program (inline function statics are shared across files). */
inline host_test_case *&host_test_first(void) { static host_test_case *first = nullptr; return first; }
inline int &host_test_failures(void) { static int failures = 0; return failures; }
inline const char *&host_test_current(void) { static const char *name = ""; return name; }

struct host_test_registrar {
    host_test_case entry;
    host_test_registrar(const char *name, host_test_fn fn) : entry{name, fn, nullptr}
    {
        host_test_case **tail = &host_test_first();
        while (*tail) tail = &(*tail)->next;
        *tail = &entry;
    }
};

#define TEST(name)                                                   \
    static void name(void);                                          \
    static host_test_registrar name##_registrar(#name, name);        \
    static void name(void)

inline void host_test_fail(const char *file, int line, const char *what)
{
    host_test_failures()++;
    printf("       %s:%d in %s: %s\n", file, line, host_test_current(), what);
}

#define EXPECT_TRUE(cond)                                                            \
    do {                                                                             \
        if (!(cond)) host_test_fail(__FILE__, __LINE__, "expected " #cond);          \
    } while (0)

#define EXPECT_FALSE(cond) EXPECT_TRUE(!(cond))

#define EXPECT_EQ(a, b)                                                              \
    do {                                                                             \
        if (!((a) == (b))) host_test_fail(__FILE__, __LINE__, "expected " #a " == " #b); \
    } while (0)

#define EXPECT_STREQ(a, b)                                                           \
    do {                                                                             \
        const char *host_test_a_ = (a), *host_test_b_ = (b);                         \
        if (strcmp(host_test_a_, host_test_b_) != 0) {                               \
            char host_test_msg_[320];                                                \
            snprintf(host_test_msg_, sizeof(host_test_msg_), "expected \"%s\" == \"%s\"", \
                     host_test_a_, host_test_b_);                                    \
            host_test_fail(__FILE__, __LINE__, host_test_msg_);                      \
        }                                                                            \
    } while (0)

inline int host_test_exit_code(void)
{
    return host_test_failures() ? 1 : 0;
}

/* From now on. SIGALRM has no handler on purpose: the thread sanitizer would hold it back while the test hangs. */
inline void host_test_limit_time(unsigned seconds)
{
    setvbuf(stdout, NULL, _IOLBF, 0);
    alarm(seconds);
}

#define HOST_TEST_LIMIT_S 120       /* one test, on a Mac that is busy with other builds */

/* Runs every registered test in registration order; returns the process exit code. */
inline int host_test_run_all(void)
{
    int tests = 0, failed_tests = 0;
    setvbuf(stdout, nullptr, _IOLBF, BUFSIZ);     /* also through a pipe: a crash must not take the names before it */
    for (host_test_case *t = host_test_first(); t; t = t->next) {
        const int before = host_test_failures();
        host_test_current() = t->name;
        host_test_limit_time(HOST_TEST_LIMIT_S);
        t->fn();
        tests++;
        const bool ok = host_test_failures() == before;
        if (!ok) failed_tests++;
        printf("  %s %s\n", ok ? "ok  " : "FAIL", t->name);
    }
    alarm(0);
    printf("\n%d tests, %d failed\n", tests, failed_tests);
    return host_test_exit_code();
}
