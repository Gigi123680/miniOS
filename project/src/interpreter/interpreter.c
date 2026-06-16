/**
 * interpreter.c implements the command interpreter for the shell.
 * It takes the parsed user input and executes the corresponding commands.
 * Each command is handled by a dedicated function, and the interpreter
 * function routes the input to the appropriate command function based on
 * the command name.
 * Commands are implemented in this file as well.
 */
#include "interpreter.h"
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

// Forward declarations of all command functions
int badcommand();
int badcommandFileDoesNotExist();
int help();
int quit();
int set(char *var, char *value);
int print(char *var);
int old_source(char *script);
int badcommandFileDoesNotExist();
int echo(char *string);
int my_touch(char *fileName);
int my_ls();
int my_cd(char *dir);
int my_mkdir(char *dir);
int run(char *command[], int len);
int source(char *script);
int source_A2(char *script);
int exec_A2(char *scripts[], POLICIES policy, bool background_mode);
int exec(char *scripts[], POLICIES policy, bool background_mode,
         char **unique_script_names);
bool exec_parse_input(char *args[], int args_size, char **scripts,
                      POLICIES *policy, bool *background_mode);
char **A3_exec_parse_input(char *args[], int args_size, char **scripts,
                           POLICIES *policy, bool *background_mode);
bool arr_snippet(char **result, char *arr[], int start_index, int len);

// Interpret commands and their arguments
int interpreter(char *command_args[], int args_size) {
  int i;

  // no command or too many arguments
  if (args_size < 1) {
    return badcommand();
  }
  // terminate args at newlines
  for (i = 0; i < args_size; i++) {
    command_args[i][strcspn(command_args[i], "\r\n")] = 0;
  }

  // help
  if (strcmp(command_args[0], "help") == 0) {
    if (args_size != 1)
      return badcommand();
    return help();

  }
  // quit
  else if (strcmp(command_args[0], "quit") == 0) {
    if (args_size != 1)
      return badcommand();
    return quit();

  }
  // set
  else if (strcmp(command_args[0], "set") == 0) {
    if (args_size != 3)
      return badcommand();
    return set(command_args[1], command_args[2]);

  }
  // print
  else if (strcmp(command_args[0], "print") == 0) {
    if (args_size != 2)
      return badcommand();
    return print(command_args[1]);

  }
  // old_source
  else if (strcmp(command_args[0], "old_source") == 0) {
    if (args_size != 2)
      return badcommand();
    return old_source(command_args[1]);

  }
  // echo
  else if (strcmp(command_args[0], "echo") == 0) {
    if (args_size != 2) { // echo just needs 1 arg
      return badcommand();
    }
    return echo(command_args[1]);

  }
  // my_touch
  else if (strcmp(command_args[0], "my_touch") == 0) {
    if (args_size != 2) { // touch just needs 1 arg
      return badcommand();
    }
    return my_touch(command_args[1]);
  }
  // my_ls
  else if (strcmp(command_args[0], "my_ls") == 0) {
    if (args_size != 1) { // ls has no arguments
      return badcommand();
    }
    return my_ls();
  }
  // my_cd
  else if (strcmp(command_args[0], "my_cd") == 0) {
    if (args_size != 2) { // cd just needs 1 arg
      return badcommand();
    }
    return my_cd(command_args[1]);
  }
  // my_mkdir
  else if (strcmp(command_args[0], "my_mkdir") == 0) {
    if (args_size != 2) { // mkdir just needs 1 arg
      return badcommand();
    }
    return my_mkdir(command_args[1]);
  }
  // run
  else if (strcmp(command_args[0], "run") == 0) {
    if (args_size < 2) { // run needs at least 1 arg
      return badcommand();
    } else {
      // create NULL terminated sub-array excluding "run"
      char **command = malloc(args_size * sizeof(char *));
      if (command == NULL) { // malloc failed
        logd(TAG, INFO, "Memory allocation failed\n");
        return 1;
      }
      if (!arr_snippet(command, command_args, 1, args_size)) {
        free(command);
        return 1; // snippet creation failed
      }
      command[args_size - 1] = NULL; // Null-terminate the array
      int result = run(command, args_size - 1);
      free(command);
      return result;
    }
  }
  // A2 source
  else if (strcmp(command_args[0], "source_A2") == 0) {
    if (args_size != 2) {
      return badcommand();
    }
    return source_A2(command_args[1]);
  }
  // A3 source
  else if (strcmp(command_args[0], "source") == 0) {
    if (args_size != 2) {
      return badcommand();
    }
    return source(command_args[1]);
  }
  // exec_A2 LEGACY exec
  else if (strcmp(command_args[0], "exec_A2") == 0) {
    if (args_size < 3 || args_size > 6) {
      return badcommand();
    }

    char **args = malloc((args_size - 1) * sizeof(char *));
    if (args == NULL) { // malloc failed
      logd(TAG, INFO, "Memory allocation failed for parsing exec args\n");
      return 1;
    }
    // extract args excluding "exec"
    if (!arr_snippet(args, command_args, 1, args_size)) {
      free(args);
      return 1; // snippet creation failed
    }
    char *scripts[4]; // max scripts size is 3 + NULL = 4
    POLICIES policy;
    bool background_mode;
    if (!exec_parse_input(args, args_size - 1, scripts, &policy,
                          &background_mode)) {
      free(args);
      badcommand();
      logd(TAG, INFO, "Unknown policy or duplicate script found\n");
      return 1; // parsing failed
    }
    int result = exec_A2(scripts, policy, background_mode);
    free(args);
    return result;
  }
  // A3 exec
  else if (strcmp(command_args[0], "exec") == 0) {
    if (args_size < 3 || args_size > 6) {
      return badcommand();
    }

    char **args = malloc((args_size - 1) * sizeof(char *));
    if (args == NULL) { // malloc failed
      logd(TAG, INFO, "Memory allocation failed for parsing exec args\n");
      return 1;
    }
    // extract args excluding "exec"
    if (!arr_snippet(args, command_args, 1, args_size)) {
      free(args);
      return 1; // snippet creation failed
    }
    char *scripts[4]; // max scripts size is 3 + NULL = 4
    POLICIES policy;
    bool background_mode;

    int result = exec(scripts, policy, background_mode,
                      A3_exec_parse_input(args, args_size - 1, scripts, &policy,
                                          &background_mode));
    free(args);
    return result;
  }
  // unknown command
  else {
    return badcommand();
  }
}

/**
 * Behaves similarly to exec in A2 (see exec_A2 documentation), but with the new
 * features.
 */
int exec(char *scripts[], POLICIES policy, bool background_mode,
         char **unique_script_names) {
  logd(TAG, ERROR,
       "ENTERING EXEC\n================================================\n");
  ready_queue *rq = NULL;
  if (!global_shell_state.background_mode) {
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
    rq = global_shell_state.sched->rq;
  }

  char *msg = concat_til_null(scripts, MAX_USER_INPUT);
  logd(TAG, ERROR, "Scripts to be executed: %s\n", msg);
  free(msg);

  // load each script, create PCB, and enqueue
  char *script_names[4] = {NULL};
  int script_names_index = 0;
  CodeBlock *cbs[4] = {NULL};
  PCB *pcbs[4] = {NULL};
  int pcbs_index = 0;
  for (int i = 0; scripts[i] != NULL; i++) {
    logd(TAG, ERROR, "Loading script: %s\n", scripts[i]);

    // check if code block already created for duplicate script name
    bool is_duplicate = false;
    for (int j = 0; script_names[j] != NULL; j++) {
      if (strcmp(script_names[j], scripts[i]) == 0) {
        logd(TAG, ERROR, "Duplicate script name. Reuse same CodeBlock\n");
        logd(TAG, ERROR, "PID %d reusing CodeBlock of PID %d\n", pcbs_index,
             pcbs[j]->pid);
        // reuse existing codeblock
        PCB *pcb = new_pcb(cbs[j]);
        pcbs[pcbs_index++] = pcb;
        is_duplicate = true;
        break;
      }
    }
    if (is_duplicate) {
      continue;
    }

    // create new codeblock for new script name
    logd(TAG, ERROR, "New script name. Creating new CodeBlock\n");
    script_names[script_names_index] = scripts[i];
    FILE *file = fopen(scripts[i], "rt");
    if (file == NULL) { // bad file name
      logd(TAG, INFO, "FATAL: Failed to open script: %s. Exiting...\n",
           scripts[i]);
      queue_deep_free(rq);
      badcommand();
      exit(1);
    }
    CodeBlock *codeBlock = load_script(file);
    if (codeBlock == NULL) {
      logd(TAG, INFO, "FATAL: Failed to load script: %s. Exiting...\n",
           scripts[i]);
      queue_deep_free(rq);
      exit(1);
    }
    fclose(file);
    cbs[script_names_index++] = codeBlock;

    // create PCB
    logd(TAG, ERROR, "Creating PCB for script: %s\n", scripts[i]);
    PCB *pcb = new_pcb(codeBlock);
    if (pcb == NULL) { // PCB creation failed
      logd(TAG, INFO, "PCB creation failed for script: %s\n", scripts[i]);
      queue_deep_free(rq);
      return 1;
    }
    pcbs[pcbs_index++] = pcb;
  }

  // create the brother_pcbs array for each pcb. Note that the pcb itself
  // will also be inside this array, this is intended.
  for (int i = 0; pcbs[i] != NULL; i++) {
    // check for same codeblock pointer in other pcbs
    logd(TAG, ERROR, "Updating brother PCBs for PID %d\n", pcbs[i]->pid);
    for (int j = 0; pcbs[j] != NULL; j++) {
      if (pcbs[i]->code_block == pcbs[j]->code_block) {
        // find empty spot to fill
        logd(TAG, ERROR, "Adding PID %d as brother PCB to PID %d\n",
             pcbs[j]->pid, pcbs[i]->pid);
        for (int k = 0; k < 100; k++) {
          if (pcbs[i]->brother_pcbs[k] == NULL) {
            pcbs[i]->brother_pcbs[k] = pcbs[j];
            break;
          }
        }
      }
    }
  }
  // lazy load each codeblock's first two pages into RAM
  for (int i = 0; cbs[i] != NULL; i++) {
    // collect all brother pcbs for this codeblock
    PCB *brother_pcbs[100] = {NULL};
    int index = 0;
    for (int j = 0; pcbs[j] != NULL; j++) {
      if (pcbs[j]->code_block == cbs[i]) {
        brother_pcbs[index++] = pcbs[j];
      }
    }
    logd(TAG, ERROR, "Lazy loading CodeBlock for script: %s\n",
         script_names[i]);
    lazy_load_page(cbs[i], brother_pcbs);
  }
  // enqueue all pcbs
  for (int i = 0; pcbs[i] != NULL; i++) {
    logd(TAG, ERROR, "Enqueuing PCB with PID %d into ready queue\n",
         pcbs[i]->pid);
    enqueue(rq, pcbs[i]);
  }

  logd(TAG, ERROR, "Ready queue populated with scripts.\n");
  display_spots(rq);

  scheduler *sched = global_shell_state.sched;
  // init scheduler if not in background mode
  if (!global_shell_state.background_mode) {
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

  // run the scheduler
  logd(TAG, ERROR, "Running scheduler\n");
  if (sched == NULL) { // sanity check
    logd(TAG, INFO,
         "Scheduler is NULL in exec when trying to run scheduler.\n");
    return 1;
  }
  schedule(sched);
  return 0;
}

/**
 * LEGACY FUNCTION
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
  if (!global_shell_state.background_mode) {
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
    rq = global_shell_state.sched->rq;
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

  scheduler *sched = global_shell_state.sched;
  // init scheduler if not in background mode
  if (!global_shell_state.background_mode) {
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
  if (background_mode) {
    logd(TAG, ERROR, "Entering background mode by current exec.\n");
    // update global shell state
    global_shell_state.background_mode = true;
    global_shell_state.sched = sched;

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

  // run the scheduler
  /**
   * In background mode, the scheduler will first dequeue the `batch script
   * process` PCB, since it is enqueued at the top of the ready queue. This
   * process will run for its time slice. For further execs in side of `batch
   * script process`, they will create new PCBs, but will use the existing ready
   * queue and scheduler. This is implemented with a global flag in the shell
   * module to indicate whether we are in background mode or not.
   */
  logd(TAG, ERROR, "Running scheduler\n");
  if (sched == NULL) { // sanity check
    logd(TAG, INFO,
         "Scheduler is NULL in exec when trying to run scheduler.\n");
    return 1;
  }
  schedule(sched);
  return 0;
}

/**
 * check_same_script checks for duplicate script filenames in the scripts
 * array. Returns true if duplicates are found, false otherwise.
 */
bool check_same_script(char **scripts) {
  for (int i = 0; scripts[i] != NULL; i++) {
    for (int j = i + 1; scripts[j] != NULL; j++) {
      if (strcmp(scripts[i], scripts[j]) == 0) {
        logd(TAG, INFO, "Duplicate script found: %s\n", scripts[i]);
        return true;
      }
    }
  }
  return false;
}

/**
 * Extracts the unique scripts names from input.
 * Returns a null terminated array contianing the unique script names.
 */
char **get_script_names(char **scripts) {
  char **script_names = malloc(4 * sizeof(char *));
  if (script_names == NULL) {
    fprintf(stderr, "Memory allocation failed for script_names\n");
    return NULL;
  }
  // Initialize the array to NULL
  for (int i = 0; i < 4; i++) {
    script_names[i] = NULL;
  }

  int k = 0;
  for (int i = 0; scripts[i] != NULL; i++) {
    bool exists = false;
    for (int j = 0; script_names[j] != NULL; j++) {
      if (strcmp(scripts[i], script_names[j]) == 0) {
        exists = true;
        break;
      }
    }
    if (!exists) {
      script_names[k++] = scripts[i];
    }
  }
  return script_names;
}

/**
 * Similar to exec_parse_input (see exec_parse_input documentation for more
 * detail), now returns an array of the unique script names instead.
 */
char **A3_exec_parse_input(char *args[], int args_size, char **scripts,
                           POLICIES *policy, bool *background_mode) {
  // check for background mode
  if (strcmp(args[args_size - 1], "#") == 0) {
    logd(TAG, ERROR, "Background mode flag detected\n");
    *background_mode = true;
    args_size--;
  } else {
    *background_mode = false;
  }
  logd(TAG, ERROR, "Background mode: %d\n", *background_mode);

  // parse policy
  logd(TAG, ERROR, "Parsing policy: %s\n", args[args_size - 1]);
  *policy = str_to_POLICIES(args[args_size - 1]);
  if (*policy == ERR) {
    badcommand();
    logd(TAG, INFO, "Invalid scheduling policy: %s\n", args[args_size - 1]);
    return false;
  }
  logd(TAG, ERROR,
       "Scheduling policy parsed: %d. 0 = FCFS, 1 = SJF, 2 = RR, 3 = AGING, 4 "
       "= RR30, 5 = ERR\n",
       *policy);
  args_size--;

  // parse scripts
  int nbr_scripts = args_size;
  for (int i = 0; i < nbr_scripts; i++) {
    logd(TAG, ERROR, "Parsing script: %s\n", args[i]);
    scripts[i] = args[i];
  }
  scripts[nbr_scripts] = NULL; // null terminate
  char *w = concat_til_null(scripts, MAX_USER_INPUT);
  logd(TAG, ERROR, "Scripts parsed: %s\n", w);
  free(w);

  return get_script_names(scripts);
}

/**
 * LEGACY function for A2 exec
 * exec_parse_input parses the arguments for the exec command.
 * It extracts the script filenames, scheduling policy, and background mode
 * flag. Returns true on successful parsing, false on error (invalid policy or
 * duplicate script).
 * NOTE: scripts array must be pre-allocated with enough
 * space for the script names and a NULL terminator.
 */
bool exec_parse_input(char *args[], int args_size, char **scripts,
                      POLICIES *policy, bool *background_mode) {
  // check for background mode
  if (strcmp(args[args_size - 1], "#") == 0) {
    logd(TAG, ERROR, "Background mode flag detected\n");
    *background_mode = true;
    args_size--;
  } else {
    *background_mode = false;
  }
  logd(TAG, ERROR, "Background mode: %d\n", *background_mode);

  // parse policy
  logd(TAG, ERROR, "Parsing policy: %s\n", args[args_size - 1]);
  *policy = str_to_POLICIES(args[args_size - 1]);
  if (*policy == ERR) {
    badcommand();
    logd(TAG, INFO, "Invalid scheduling policy: %s\n", args[args_size - 1]);
    return false;
  }
  logd(TAG, ERROR,
       "Scheduling policy parsed: %d. 0 = FCFS, 1 = SJF, 2 = RR, 3 = AGING, 4 "
       "= RR30, 5 = ERR\n",
       *policy);
  args_size--;

  // parse scripts
  int nbr_scripts = args_size;
  for (int i = 0; i < nbr_scripts; i++) {
    logd(TAG, ERROR, "Parsing script: %s\n", args[i]);
    scripts[i] = args[i];
  }
  scripts[nbr_scripts] = NULL; // null terminate
  char *w = concat_til_null(scripts, MAX_USER_INPUT);
  logd(TAG, ERROR, "Scripts parsed: %s\n", w);
  free(w);

  return check_same_script(scripts) == false;
}

/**
 * Similar to source_A2 (see source_A2 documentation for more detail), update
 * with demand paging.
 */
int source(char *script) {
  FILE *p = fopen(script, "rt");
  if (p == NULL) {
    logd(TAG, INFO, "Failed to open script file: %s\n", script);
    return 1;
  }

  // init code block, pcb, ready queue, scheduler
  CodeBlock *codeBlock;
  codeBlock = load_script(p);
  fclose(p);

  logd(TAG, ERROR, "Creating PCB for script: %s\n", script);
  PCB *pcb = new_pcb(codeBlock);
  if (pcb == NULL) {
    logd(TAG, INFO, "PCB creation failed in source\n");
  }
  pcb->brother_pcbs[0] = pcb; // only pcb in this process
  lazy_load_page(codeBlock, pcb->brother_pcbs);

  logd(TAG, ERROR, "Creating ready queue and enqueueing PCB\n");
  ready_queue *rq =
      queue_init(POLICY_to_QueueType(RR), POLICY_to_Comparator(RR));
  if (rq == NULL) {
    logd(TAG, INFO, "Ready queue creation failed in source\n");
  }
  logd(TAG, ERROR, "Enqueuing PCB with PID %d into ready queue\n", pcb->pid);
  enqueue(rq, pcb);
  scheduler *sched = scheduler_init(RR, rq);
  if (sched == NULL) {
    logd(TAG, INFO, "Scheduler creation failed in source\n");
    return 1;
  }

  // run the scheduler
  schedule(sched);
  return 0;
}

/**
 * LEGACY FUNCTION for A2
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

/**
 * run executes a system command by forking a child process and using execvp.
 * It waits for the child process to complete and returns its exit status.
 * If fork or exec fails, it logs an error and returns 1.
 * The command is provided as an array of strings, with the first element
 * being the command name and the rest being its arguments. The array must
 * be NULL-terminated.
 */
int run(char *command[], int len) {
  fflush(NULL); // flush all stdio buffers before fork
  pid_t pid = fork();

  if (pid == 0) { // child process
    // exec the command
    if (execvp(command[0], command) == -1) { // exec failed
      char *w = concat(command, len, MAX_USER_INPUT);
      logd(TAG, INFO, "exec failed with: %s\n", w);
      free(w);
      badcommand();
      fflush(stdout);
      _exit(127); // use _exit to avoid flushing stdio buffers again
    }
  } else if (pid > 0) { // parent process
    int status;
    waitpid(pid, &status, 0); // wait for child to finish
    if (WIFEXITED(status)) {  // child exited normally
      int exit_code = WEXITSTATUS(status);
      logd(TAG, ERROR, "Child process exited with status: %d\n", exit_code);
      return exit_code; // return child's exit status
    } else {            // child did not exit normally
      logd(TAG, INFO, "FATAL: child process did not terminate normally\n");
      return 1;
    }
  } else { // fork failed
    logd(TAG, INFO, "FATAL: fork failed\n");
    badcommand();
    return 1;
  }
  return -1; // should not reach here
}

/**
 * echo takes 1 argument.
 * If the argument starts with a '$', it treats it as a variable name,
 * and retrieves its value from memory. If the variable exists, it prints its
 * value. If the variable does not exist, it prints a newline and logs an error.
 * If the argument does not start with a '$', it prints the argument as is.
 */
int echo(char *string) {
  if (string[0] == '$') {                // check if input is a variable
    char *varName = string + 1;          // strip starting $
    if (mem_get_value(varName).exists) { // variable exists
      printf("%s\n", mem_get_value(varName).value);
      return 0;
    } else { // variable does not exist
      printf("\n");
      logd(TAG, INFO, "Variable %s not found in memory\n", varName);
      return 1; // indicate error if variable not found
    }
  }
  // Not a variable, print the string as is
  printf("%s\n", string);
  return 0;
}

/**
 * my_touch takes 1 argument.
 * Takes a single filename as input and creates an empty file with that name if
 * it doesn't already exist. Else, it updates the file's last modified timestamp
 * and does not delete its contents. Returns 0 on success, 1 on failure
 */
int my_touch(char *fileName) {

  if (fileName == NULL) { // check for null pointer
    return 1;
  }

  if (((strlen(fileName) > MAX_FILE_NAME)) ||
      (strlen(fileName) == 0)) { // check for fileName with valid length
    return 1;
  }

  FILE *fp = fopen(
      fileName,
      "a"); // open file in append mode, dont overwrite contwent (not 'w' mode)
  if (fp == NULL) { // check if file was opened successfully
    return 1;
  }

  fclose(fp); // close the file
  return 0;
}

/**
 * Sorting algorithm for ls command.
 * Files starting with '.' come first, then files starting with numbers, then
 * files starting with letters (case insensitive, but uppercase before
 * lowercase), then other characters Returns -1 if name1 should come before
 * name2, 1 if name2 should come before name1 and 0 if they are equal
 */
int rulesForSorting(char *name1, char *name2) {
  unsigned char firstCharName1 = (unsigned char)name1[0];
  unsigned char firstCharName2 = (unsigned char)name2[0];

  int categoryName1, categoryName2;

  // Categorize first character of both names

  // First character of name1
  if (firstCharName1 == '.') { // files starting with '.' come first
    categoryName1 = 0;
  } else if (isdigit(firstCharName1)) { // then files starting with numbers
    categoryName1 = 1;
  } else if (isalpha(firstCharName1)) { // then files starting with letters
    categoryName1 = 2;
  } else {
    categoryName1 = 3; // then other characters
  }

  // First character of name2 (same process as name1)
  if (firstCharName2 == '.') {
    categoryName2 = 0;
  } else if (isdigit(firstCharName2)) {
    categoryName2 = 1;
  } else if (isalpha(firstCharName2)) {
    categoryName2 = 2;
  } else {
    categoryName2 = 3;
  }

  // Smaller category number comes first
  if (categoryName1 != categoryName2) {
    if (categoryName1 < categoryName2) {
      return -1;
    } else {
      return 1;
    }
  }

  // If both names start with letter so check upper or lower sorting
  if (categoryName1 == 1) {
    char upperName1 = toupper(firstCharName1);
    char upperName2 = toupper(firstCharName2);

    // Different first letter
    if (upperName1 != upperName2) {
      if (upperName1 < upperName2) {
        return -1;
      } else {
        return 1;
      }
    }
    // Same first letter but different case (upper before lower)
    if (firstCharName1 != firstCharName2) {
      if (isupper(firstCharName1) && islower(firstCharName2)) {
        return -1;
      }
      if (isupper(firstCharName2) && islower(firstCharName1)) {
        return 1;
      }
    }
  }

  return strcmp(name1, name2);
}

/**
 * my_ls does not take any arguments. Else will return "Unknown Command" by
 * default Each file or follder name is copied with malloc to a list of strings
 * The list is sorted according to the rulesForSorting function + bubble sort
 * Returns 0 on success, 1 on failure
 */
int my_ls() {
  DIR *directory;
  struct dirent *fileOrFolderEntry;
  int countFiles = 0;
  char *entryNames[MAX_NBR_ENTRIES_IN_DIR];

  directory = opendir(".");
  if (directory == NULL) { // check if opendir worked
    return 1;
  }

  // Read all entries in current directory and store their names in entryNames
  // array
  while ((fileOrFolderEntry = readdir(directory)) != NULL) {

    if (countFiles >=
        MAX_NBR_ENTRIES_IN_DIR) { // limit current directory to 1000 entries
      break;
    }

    entryNames[countFiles] = malloc(strlen((*fileOrFolderEntry).d_name) + 1);
    if (entryNames[countFiles] == NULL) { // check if malloc worked
      for (int k = 0; k < countFiles; k++) {
        free(entryNames[k]); // free memory if malloc failed
      }

      closedir(directory);
      return 1;
    }

    strcpy(entryNames[countFiles], (*fileOrFolderEntry).d_name);
    countFiles++;
  }
  closedir(directory);

  // Bubble sort according to rulesForSorting
  for (int i = 0; i < countFiles - 1; i++) {
    for (int j = 0; j < countFiles - i - 1; j++) {
      if (rulesForSorting(entryNames[j], entryNames[j + 1]) > 0) {
        char *temp = entryNames[j];
        entryNames[j] = entryNames[j + 1];
        entryNames[j + 1] = temp;
      }
    }
  }

  // Print sorted list and free memory
  for (int i = 0; i < countFiles; i++) {
    printf("%s\n", entryNames[i]);
    free(entryNames[i]);
  }

  return 0;
}

/**
 * my_cd takes 1 argument. Checks if directory name is non-null, empty string,
 * is alphameric and exists in current directory Prints "Bad command: my_cd"
 * only if directory does not exist in current directory (ambiguous in
 * instructions if it should print that sentence in every failure case or just
 * if directory does not exist in curr dir) Returns 0 on success, 1 on failure
 */
int my_cd(char *directory) {
  if (directory == NULL ||
      directory[0] == '\0') { // fail on pointer or empty string
    return 1;
  }

  // Check if directory is only letters and/or nbrs (aka alphanumeric)
  for (int i = 0; directory[i] != '\0'; i++) {
    if (!isalnum((unsigned char)directory[i])) {
      return 1;
    }
  }

  // Printing 'Bad command: my_cd' if directiory does not exist in curr
  // directory
  if (chdir(directory) != 0) {
    printf("Bad command: my_cd\n");
    return 1;
  }

  return 0;
}

/**
 * my_mkdir takes 1 argument.
 * Case 1: argument starts with a '$' (is a variable). Check if variable exists
 * in memory and if its value is a single alphanumeric token. If so, it creates
 * directory with that name Case 2: argument is a directory name. Check if its a
 * single alphanumeric token. If so, creates directory with that name Note for
 * Case 2: not including "Bad command: my_mkdir" print statement in failure
 * cases since instructions do not specify it for this case In all other failure
 * cases, return 1 Returns 0 on success, 1 on failure
 */
int my_mkdir(char *directory) {
  if (directory == NULL ||
      directory[0] == '\0') { // fail on pointer or empty string
    return 1;
  }

  // Case 1: my_mkdir $var
  if (directory[0] == '$') {       // check if input is a variable
    char *varName = directory + 1; // strip starting $
    if (mem_get_value(varName).exists) {
      // Check if its single alphanumeric token
      char *value = mem_get_value(varName).value;
      int strlength = strlen(value);
      if (strlength == 0) {
        printf("Bad command: my_mkdir\n");
        return 1;
      }
      for (int i = 0; value[i] != '\0'; i++) {
        if (!isalnum((unsigned char)value[i])) {
          printf("Bad command: my_mkdir\n");
          return 1;
        }
      }

      // Create directory since var exists and is single alphanumeric token

      if (mkdir(value, 0777) != 0) { // mkdir failed
        return 1;
      }

      return 0; // Directory created successfully
    }

    // Var does not exist in memory
    else {
      printf("Bad command: my_mkdir\n");
      return 1;
    }
  }

  // Case 2: my_mkdir dirname
  int strlength = strlen(directory);
  if (strlength == 0) {
    return 1;
  }

  // Check if directory is only letters and/or nbrs (aka alphanumeric) (like
  // above)
  for (int i = 0; directory[i] != '\0'; i++) {
    if (!isalnum((unsigned char)directory[i])) {
      return 1;
    }
  }

  if (mkdir(directory, 0777) != 0) { // mkdir failed
    return 1;
  }
  return 0; // Directory created successfully
}

int help() {

  // note the literal tab characters here for alignment
  char help_string[] = "COMMAND			DESCRIPTION\n \
help			Displays all the commands\n \
quit			Exits / terminates the shell with “Bye!”\n \
set VAR STRING		Assigns a value to shell memory\n \
print VAR		Displays the STRING assigned to VAR\n \
source SCRIPT.TXT	Executes the file SCRIPT.TXT\n ";
  printf("%s\n", help_string);
  return 0;
}

int quit() {
  printf("Bye!\n");
  exit(0);
}

int set(char *var, char *value) {
  // Challenge: allow setting VAR to the rest of the input line,
  // possibly including spaces.

  // Hint: Since "value" might contain multiple tokens, you'll need to loop
  // through them, concatenate each token to the buffer, and handle spacing
  // appropriately. Investigate how `strcat` works and how you can use it
  // effectively here.

  mem_set_value(var, value);
  return 0;
}

int print(char *var) {
  printf("%s\n", mem_get_value(var).value);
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

int badcommand() {
  printf("Unknown Command\n");
  return 1;
}

// For source command only
int badcommandFileDoesNotExist() {
  printf("Bad command: File not found\n");
  return 3;
}

/**
 * arr_snippet creates a new array containing a snippet of the input array
 * starting from start_index to the end of the array.
 * The result array must be pre-allocated with enough space to hold the
 * snippet.
 * Returns true on success, false if start_index is out of bounds.
 */
bool arr_snippet(char **result, char *arr[], int start_index, int len) {
  if (start_index < 0 || start_index >= len) {
    return false; // Invalid start index
  }
  for (int i = start_index; i < len; i++) {
    result[i - start_index] = arr[i];
  }
  return true;
}