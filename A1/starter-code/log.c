#include <stdlib.h>
#include <stdarg.h>
#include <stdio.h>
#include "log.h"

struct log_tag SHELL = { "SHELL", OFF };
struct log_tag INTERPRETER = { "INTERPRETER", OFF };
struct log_tag SHELLMEMORY = { "SHELLMEMORY", OFF };
struct log_tag LOG = { "LOG", OFF };

/**
 * Takes a log_tag and a log_level, set that log_tag to that log_level
 */
void logd_level_set(struct log_tag *tag, log_level status) {
    tag->level = status;
}

/**
 * Takes a log_tag and a format string with variable arguments, print the formatted
 * string to stderr if the log_tag is ON. Otherwise, do nothing.
 * Each log message is prefixed with the tag name in square brackets.
 */
void logd(struct log_tag *tag, const char *fmt, ...) {
    if (tag->level == OFF) {
        return; // logging is disabled for this tag
    }
    va_list args;
    va_start(args, fmt);

    // debug messages go to stderr
    fprintf(stderr, "[%s] ", tag->TAG);       // prefix with tag
    vfprintf(stderr, fmt, args);         // print the formatted string
    fprintf(stderr, "\n");

    va_end(args);
}