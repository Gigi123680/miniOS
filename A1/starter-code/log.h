/*
 * log.h
 * Logging utilities for the shell project.
 * 
 * This header provides:
 *   - Log levels (ON/OFF) and log tags for different modules.
 *   - Functions to set log levels and log messages for debugging and tracing.
 * 
 * Usage:
 *   1. Each module (SHELL, INTERPRETER, SHELLMEMORY, LOG) has a predefined log tag.
 *   2. To enable or disable logging for a module, use logd_level_set:
 *        logd_level_set(&SHELL, ON); // Enable logging for the shell module
 *        logd_level_set(&INTERPRETER, OFF); // Disable logging for interpreter
 *   3. To print a log message (if the tag's level is ON), use logd:
 *        logd(&SHELL, "Shell started with PID %d", getpid());
 *      This prints a formatted message prefixed by the tag name.
 *   4. Only messages for tags with level ON will be printed.
 * 
 * Example:
 *   logd_level_set(&SHELL, ON);
 *   logd(&SHELL, "Starting shell...");
 *   logd_level_set(&SHELL, OFF);
 *   logd(&SHELL, "This will not be printed.");
 */

#define bool int
#define true 1
#define false 0

// Log levels: ON or OFF
typedef enum { ON = true, OFF = false } log_level;

// Log tags for different modules
struct log_tag {
    char *TAG;
    log_level level;
};

// Predefined log tags for modules
extern struct log_tag SHELL;
extern struct log_tag INTERPRETER;
extern struct log_tag SHELLMEMORY;
extern struct log_tag LOG;

// Sets the log level (ON/OFF) for a specific log tag/module.
void logd_level_set(struct log_tag *tag, log_level level);

// Logs a formatted message for a specific log tag/module.
// Usage similar to printf.
void logd(struct log_tag *tag, const char *format, ...);
