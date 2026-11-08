#include <stdio.h>
#include <time.h>
#include <stdarg.h>

#include "logger.h"

static const char *level_name[] = {
    [DEBUG]   = "DEBUG",
    [INFO]    = "INFO",
    [WARNING] = "WARNING",
    [ERROR]   = "ERROR"
};

static const char *level_color[] = {
    [DEBUG]   = "\033[36m",  /* cyan   */
    [INFO]    = "\033[32m",  /* green  */
    [WARNING] = "\033[33m",  /* yellow */
    [ERROR]   = "\033[1;31m" /* red    */
};

#define RESET_COLOR "\033[0m"

#ifndef DEBUG_BUILD
    #define DEBUG_BUILD 0
#endif

extern char* identity;

void log_msg(LogLevel level, char *msg, ...) {
    if (level == DEBUG && !DEBUG_BUILD) return;

    FILE* output = level == ERROR ? stderr : stdout;

    #pragma omp critical(log_msg)
    {
        time_t t = time(NULL);
        struct tm tm;
        localtime_r(&t, &tm);

        fprintf(output, "%02d:%02d:%02d ", tm.tm_hour, tm.tm_min, tm.tm_sec);
        fprintf(output, "%s %s[%s]%s: ", identity, level_color[level], level_name[level], RESET_COLOR);

        va_list argp;
        va_start(argp, msg);
        vfprintf(output, msg, argp);
        va_end(argp);

        fprintf(output, "\n");

        fflush(output);
    }
}
