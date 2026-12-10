/**
 * @file assert.h
 *
 * @brief Assertion library.
 *
 * @date 12/10/26
 *
 * @author Tom Schmitz \<tschmitz@andrew.cmu.edu\>
 */

#ifndef ARES_ASSERT_HPP
#define ARES_ASSERT_HPP

#ifdef __cplusplus
extern "C" {
#else
#include <stdbool.h>
#endif

#include <execinfo.h>
#include <stdio.h>
#include <stdlib.h>

#include "util.h"

#ifdef NDEBUG

#define ASSERT(...)          (void)0
#define ASSERT_NO_MSG(...)   (void)0
#define ASSERT_UNREACHABLE() (void)0

#else

#ifndef MAX_BACKTRACE_SIZE
#define MAX_BACKTRACE_SIZE 256
#endif

#define Z_ASSERT_PRINT_BACKTRACE()                                             \
    do {                                                                       \
        unsigned int nptrs;                                                    \
        void *buffer[MAX_BACKTRACE_SIZE];                                      \
        char **strings;                                                        \
        nptrs = backtrace(buffer, MAX_BACKTRACE_SIZE);                         \
        strings = backtrace_symbols(buffer, nptrs);                            \
        if (strings == NULL) {                                                 \
            break;                                                             \
        }                                                                      \
        for (unsigned int j = 0; j < nptrs; j++) {                             \
            (void)fprintf(stderr, "%s\n", strings[j]);                         \
        }                                                                      \
        free(strings);                                                         \
        fprintf(stderr, "\n");                                                 \
    } while (0)

__attribute__((noreturn)) static inline void
__z_assert_fail(const char *assertion, const char *file, unsigned int line,
                const char *function) {
    (void)fprintf(stderr, "ASSERTION FAIL [%s] @ %s:%u (%s)\n", assertion, file,
                  line, function);
    abort();
}

#define Z_ASSERT_FAIL(test)                                                    \
    __z_assert_fail(STRINGIFY(test), __FILE__, __LINE__, __func__)

#define Z_ASSERT_PRINT_IMPL(fmt) (void)fprintf(stderr, fmt "\n")
#define Z_ASSERT_PRINT_FMT_IMPL(fmt, ...)                                      \
    (void)fprintf(stderr, fmt "\n", __VA_ARGS__)
#define Z_ASSERT_PRINT(fmt, ...)                                               \
    COND_CODE_0(IS_EMPTY(__VA_ARGS__),                                         \
                (Z_ASSERT_PRINT_FMT_IMPL(fmt, __VA_ARGS__)),                   \
                (Z_ASSERT_PRINT_IMPL(fmt)))

#define Z_ASSERT_NO_MSG(test)                                                  \
    do {                                                                       \
        if (!(test)) {                                                         \
            Z_ASSERT_PRINT_BACKTRACE();                                        \
            Z_ASSERT_FAIL(test)                                                \
        }                                                                      \
    } while (0)

#define Z_ASSERT_MSG_IMPL(test, fmt, ...)                                      \
    do {                                                                       \
        if (!(test)) {                                                         \
            Z_ASSERT_PRINT_BACKTRACE();                                        \
            Z_ASSERT_PRINT(fmt, __VA_ARGS__);                                  \
            Z_ASSERT_FAIL(test);                                               \
        }                                                                      \
    } while (0)

#define Z_ASSERT_MSG(test, fmt, ...) Z_ASSERT_MSG_IMPL(test, fmt, __VA_ARGS__)

#define Z_ASSERT_IMPL(test, ...)                                               \
    COND_CODE_0(IS_EMPTY(__VA_ARGS__), (Z_ASSERT_MSG(test, __VA_ARGS__)),      \
                (Z_ASSERT_NO_MSG(test)))

/**
 * Debugging macro for helping find bugs during runtime. This will
 *
 *     1. Print a backtrace
 *     2. Print the given error message (if specified)
 *     3. Print the condition, file, line number, and function
 *     4. Abort the program
 *
 * @param test Condition to check. A fatal error is raised if it is false.
 * @param ... Optional message format string followed by its arguments.
 */
#define ASSERT(test, ...)   Z_ASSERT_IMPL(test, __VA_ARGS__)

/**
 * Debugging macro for helping find bugs during runtime. This will
 *
 *     1. Print a backtrace
 *     2. Print the condition, file, line number, and function
 *     3. Abort the program
 *
 * @param test Condition to check. A fatal error is raised if it is false.
 */
#define ASSERT_NO_MSG(test) Z_ASSERT_IMPL(test)

/**
 * Debugging macro for helping find bugs during runtime. This assertion is meant
 * to be placed in areas of the code that is deemed as unreachable.
 */
#define ASSERT_UNREACHABLE()                                                   \
    ASSERT(false, "Reached an unreachable line of code")

#endif

#ifdef __cplusplus
}
#endif

#endif // ARES_ASSERT_HPP
