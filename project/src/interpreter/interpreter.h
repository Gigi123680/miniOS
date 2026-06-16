#pragma once
// interpreter executes the parsed commands
int interpreter(char *command_args[], int args_size);

// short man for built-in commands
int help();

// exit the shell
int quit();