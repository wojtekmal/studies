#include "err.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

_Noreturn void syserr(const char* fmt, ...)
{
    int err = errno; // Copy before fprintf may change it.
    va_list fmt_args;

    fprintf(stderr, "ERROR: ");

    va_start(fmt_args, fmt);
    vfprintf(stderr, fmt, fmt_args);
    va_end(fmt_args);

    char err_str[256];
    if (strerror_r(err, err_str, sizeof(err_str)) != 0)
        snprintf(err_str, sizeof(err_str), "Unknown error");

    fprintf(stderr, " (%d; %s)\n", err, err_str);

    _Exit(EXIT_FAILURE);
}

_Noreturn void fatal(const char* fmt, ...)
{
    va_list fmt_args;

    fprintf(stderr, "ERROR: ");

    va_start(fmt_args, fmt);
    vfprintf(stderr, fmt, fmt_args);
    va_end(fmt_args);

    fprintf(stderr, "\n");
    _Exit(EXIT_FAILURE);
}

_Noreturn void check_failed(
    const char* cond, const char* func, const char* file, int line, const char* fmt, ...)
{
    fprintf(stderr, "ERROR: Check failed: %s\n\tIn function %s() in %s line %d.\n", cond, func,
        file, line);

    va_list fmt_args;
    fprintf(stderr, "\t");
    va_start(fmt_args, fmt);
    vfprintf(stderr, fmt, fmt_args);
    va_end(fmt_args);

    fprintf(stderr, "\n");
    _Exit(EXIT_FAILURE);
}
