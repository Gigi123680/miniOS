#pragma once
#ifdef __cplusplus
extern "C" {
#endif

// interpreter executes the parsed commands
int interpreter(char *command_args[], int args_size);

// short man for built-in commands
int help(char *topic);

// exit the shell
int quit();

#ifdef __cplusplus
}
#endif
