#ifndef MIM_ERR_H
#define MIM_ERR_H

#include <errno.h>
#include <stdnoreturn.h>

/* Assert that expression evaluates to zero (or use the result as error number). */
#define ASSERT_ZERO(expr)                                                                          \
    do {                                                                                           \
        int r = (expr);                                                                            \
        if (r != 0) {                                                                              \
            errno = r;                                                                             \
            syserr("Failed: %s\n\tIn function %s() in %s line %d.\n\tErrno: ", #expr, __func__,    \
                __FILE__, __LINE__);                                                               \
        }                                                                                          \
    } while (0)

/*
    Assert that expression doesn't evaluate to -1 (as most system functions do in case of error).

    Use as a function, with a semicolon, like: ASSERT_SYS_OK(close(fd));
    (We use a block 'do { ... } while(0)' to allow it between if () and else.)
*/
#define ASSERT_SYS_OK(expr)                                                                        \
    do {                                                                                           \
        if ((expr) == -1)                                                                          \
            syserr("System command failed: %s\n\tIn function %s() in %s line %d.\n\tErrno: ",      \
                #expr, __func__, __FILE__, __LINE__);                                              \
    } while (0)

/*
    Like assert(), but not disabled by NDEBUG, and prints a message like printf.

    Usage: CHECK(p != NULL); or CHECK(x == y, "Expected %d, got %d", y, x);
*/
#define CHECK(cond, ...)                                                                           \
    do {                                                                                           \
        if (!(cond))                                                                               \
            check_failed(#cond, __func__, __FILE__, __LINE__, "" __VA_ARGS__);                     \
    } while (0)

_Noreturn extern void check_failed(
    const char* cond, const char* func, const char* file, int line, const char* fmt, ...);

/* Prints with information about system error (errno) and quits. */
_Noreturn extern void syserr(const char* fmt, ...);

/* Prints (like printf) and quits. */
_Noreturn extern void fatal(const char* fmt, ...);

#endif
