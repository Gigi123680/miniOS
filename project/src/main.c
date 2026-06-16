/**
 * main.c is created to host the main function.
 * This is the entry point of the shell.
 * This decision is made to seperate the main function from the other
 * components, allowing for better modularity and maintainability.
 */
#include "log/log.h"
#include "shell/shell.h"
#include "shellmemory/page.h"

int main(int argc, char *argv[]) {
  // Set log levels for modules
  logd_level_set(&SHELL, INFO);
  logd_level_set(&INTERPRETER, ERROR);
  logd_level_set(&SHELLMEMORY, INFO);
  logd_level_set(&LOG, OFF);
  logd_level_set(&CODESTORE, ERROR);
  logd_level_set(&READY_QUEUE, INFO);
  logd_level_set(&SCHEDULER, ERROR);
  logd_level_set(&PCB_TAG, INFO);
  logd_level_set(&PAGE, ERROR);
  // log_level_set_all_OFF();

  init_paging();
  return shell_exec();
}