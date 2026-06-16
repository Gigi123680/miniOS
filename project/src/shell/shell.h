#pragma once
#include "../log/log.h"
#include "../scheduler/scheduler.h"

#define MAX_USER_INPUT 1000


// Parses user input into commands and arguments
// Returns 0 on success, -1 on fatal error (exit shell), or other error codes
int parseInput(char inp[]);

// Entry point for the shell
// Contains the main shell loop
int shell_exec();

// shell state struct to indicate whether in background mode and
// to hold the initialized scheduler instance for background execution.
typedef struct shell_state {
    bool background_mode;
    scheduler *sched;
} shell_state;

// Global shell state to be used in interpreter module for background exec.
extern shell_state global_shell_state;