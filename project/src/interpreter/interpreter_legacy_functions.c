#include "interpreter.h"
#include "interpreter_legacy_functions.h"
#include "../log/log.h"
#include "../scheduler/pcb.h"
#include "../scheduler/ready_queue.h"
#include "../scheduler/scheduler.h"
#include "../shell/shell.h"
#include "../shellmemory/codestore.h"
#include "../shellmemory/page.h"
#include "../shellmemory/shellmemory.h"
#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_ARGS_SIZE 3
#define MAX_FILE_NAME 100
#define MAX_NBR_ENTRIES_IN_DIR 500
#define TAG &INTERPRETER // for logging

int badcommand();
int badcommandFileDoesNotExist();

/**
 * Legacy non-paged exec path.
 * exec takes an array of script filenames, a scheduling policy, and a
 * background mode flag.
 * It loads each script into a CodeBlock, creates a PCB for each,
 * enqueues them into a ready queue based on the specified policy,
 * initializes the scheduler, and runs the scheduler to execute the scripts.
 * If background_mode is true, it reads the rest of the input file and parses
 * the remaining lines into another process that is also added to the ready
 * queue.
 * Returns 0 on success, 1 on failure.
 */
int exec_A2(char *scripts[], POLICIES policy, bool background_mode) {
  logd(TAG, ERROR,
       "ENTERING EXEC\n================================================\n");
  ready_queue *rq = NULL;
  bool already_in_background_exec = shell_in_background_exec();
  if (!already_in_background_exec) {
    logd(TAG, ERROR, "Background mode is off. Creating new ready queue.\n");
    // create new ready queue
    rq = queue_init(POLICY_to_QueueType(policy), POLICY_to_Comparator(policy));
    if (rq == NULL) { // ready queue creation failed
      logd(TAG, INFO, "Ready queue creation failed in exec\n");
      return 1;
    }
  }
  // in background mode, use existing ready queue
  else {
    logd(TAG, ERROR, "Background mode is on. Using existing ready queue.\n");
    rq = shell_active_scheduler()->rq;
  }

  char *msg = concat_til_null(scripts, MAX_USER_INPUT);
  logd(TAG, ERROR, "Scripts to be executed: %s\n", msg);
  free(msg);

  // load each script, create PCB, and enqueue
  for (int i = 0; scripts[i] != NULL; i++) {
    logd(TAG, ERROR, "Loading script: %s\n", scripts[i]);
    FILE *file = fopen(scripts[i], "rt");
    if (file == NULL) { // bad file name
      logd(TAG, INFO, "Failed to open script: %s\n", scripts[i]);
      queue_deep_free(rq);
      badcommand();
      return 1;
    }
    CodeBlock *codeBlock = load_script(file);
    if (codeBlock == NULL) {
      logd(TAG, INFO, "Failed to load script: %s\n", scripts[i]);
      queue_deep_free(rq);
      return 1;
    }
    fclose(file);
    // create PCB and enqueue
    logd(TAG, ERROR, "Creating PCB for script: %s\n", scripts[i]);
    PCB *pcb = new_pcb(codeBlock);
    if (pcb == NULL) { // PCB creation failed
      logd(TAG, INFO, "PCB creation failed for script: %s\n", scripts[i]);
      queue_deep_free(rq);
      return 1;
    }
    logd(TAG, ERROR, "Enqueuing PCB with PID %d into ready queue\n", pcb->pid);
    enqueue(rq, pcb);
  }
  logd(TAG, ERROR, "Ready queue populated with scripts.\n");
  display_spots(rq);

  scheduler *sched = shell_active_scheduler();
  // init scheduler if not in background mode
  if (!already_in_background_exec) {
    logd(TAG, ERROR,
         "Global background mode is off. Initializing scheduler with policy "
         "%d.\n",
         policy);
    if (sched != NULL) { // sanity check
      logd(TAG, INFO,
           "FATAL: Scheduler already initialized despite not in global "
           "background mode\n");
      queue_deep_free(rq);
      exit(1);
    }
    sched = scheduler_init(policy, rq);
    if (sched == NULL) { // scheduler creation failed
      logd(TAG, INFO, "Scheduler creation failed in exec\n");
      queue_deep_free(rq);
      return 1;
    }
  }

  // check for entering background mode
  if (background_mode && !already_in_background_exec) {
    logd(TAG, ERROR, "Entering background mode by current exec.\n");
    shell_enter_background_exec(sched);

    // parse all the rest of the script into another process
    logd(TAG, ERROR, "Running scheduler in background mode\n");
    logd(TAG, ERROR, "Parsing rest of the script into another process\n");
    // use the load script function from codestore to parse the rest of the
    // script since in batch mode, stdin is a file descriptor, directly pass
    // stdin to load_script
    CodeBlock *codeBlock = load_script(stdin);
    if (codeBlock == NULL) {
      logd(TAG, INFO, "Failed to load background script from stdin\n");
      queue_deep_free(rq);
      return 1;
    }

    // scheduler already created, just need to add to ready queue
    // by instruction, enqueue at the top to ensure the `batch script process`
    // runs first
    logd(TAG, ERROR, "Creating PCB for background script\n");
    PCB *batch_script_process = new_pcb(codeBlock);
    if (batch_script_process == NULL) { // PCB creation failed
      logd(TAG, INFO, "PCB creation failed for background script\n");
      queue_deep_free(rq);
      return 1;
    }
    if (!ready_queue_insert_top(rq, batch_script_process)) {
      logd(TAG, INFO, "Failed to enqueue background script PCB at top\n");
      queue_deep_free(rq);
      return 1;
    }
  }

  logd(TAG, ERROR,
       "EXITING EXEC\n================================================\n");
  schedule(sched);
  return 0;
}

/**
 * Legacy non-paged source path.
 * source takes 1 argument, a script filename.
 * It loads the script into a CodeBlock, creates a PCB for it,
 * enqueues it into a FIFO ready queue, initializes a FCFS scheduler,
 * and runs the scheduler to execute the script.
 * Returns 0 on success, 1 on failure.
 */
int source_A2(char *script) {
  FILE *p = fopen(script, "rt");
  if (p == NULL) {
    logd(TAG, INFO, "Failed to open script file: %s\n", script);
    return 1;
  }

  // init code block, pcb, ready queue, scheduler
  CodeBlock *codeBlock;
  codeBlock = load_script(p);

  logd(TAG, ERROR, "Creating PCB for script: %s\n", script);
  PCB *pcb = new_pcb(codeBlock);
  if (pcb == NULL) {
    logd(TAG, INFO, "PCB creation failed in source\n");
  }

  logd(TAG, ERROR, "Creating ready queue and enqueueing PCB\n");
  ready_queue *rq = queue_init(FIFO, length);
  if (rq == NULL) {
    logd(TAG, INFO, "Ready queue creation failed in source\n");
  }
  logd(TAG, ERROR, "Enqueuing PCB with PID %d into ready queue\n", pcb->pid);
  enqueue(rq, pcb);
  scheduler *sched = scheduler_init(FCFS, rq);
  if (sched == NULL) {
    logd(TAG, INFO, "Scheduler creation failed in source\n");
    return 1;
  }

  fclose(p);

  // run the scheduler
  schedule(sched);
  return 0;
}

int old_source(char *script) {
  int errCode = 0;
  char line[MAX_USER_INPUT];
  FILE *p = fopen(script, "rt"); // the program is in a file

  if (p == NULL) {
    return badcommandFileDoesNotExist();
  }

  fgets(line, MAX_USER_INPUT - 1, p);
  while (1) {
    errCode = parseInput(line); // which calls interpreter()
    memset(line, 0, sizeof(line));

    if (feof(p)) {
      break;
    }
    fgets(line, MAX_USER_INPUT - 1, p);
  }

  fclose(p);

  return errCode;
}
