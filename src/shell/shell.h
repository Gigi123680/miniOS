/**
 * C facing interface for shell.cpp
 */
#pragma once
#include <stdbool.h>
#include "../scheduler/scheduler.h"

#define MAX_USER_INPUT 1000

#ifdef __cplusplus
extern "C" {
#endif

// Parses user input into commands and arguments
// Returns 0 on success, -1 on fatal error (exit shell), or other error codes
int parseInput(char inp[]);

// Entry point for the shell
// Contains the main shell loop
int shell_exec();

// Returns true while the shell is executing the `exec ... #` background mode.
bool shell_in_background_exec(void);

// Records the active scheduler for background exec mode.
void shell_enter_background_exec(scheduler *sched);

// Returns the scheduler currently shared by background exec commands.
scheduler *shell_active_scheduler(void);

#ifdef __cplusplus
}
#endif
