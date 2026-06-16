#include "shell.h"
#include "log.h"

int main(int argc, char *argv[]) {
    // Set log levels for modules
    logd_level_set(&SHELL, ON);
    logd_level_set(&INTERPRETER, OFF);
    logd_level_set(&SHELLMEMORY, OFF);
    logd_level_set(&LOG, OFF);

    return shell_exec();
}