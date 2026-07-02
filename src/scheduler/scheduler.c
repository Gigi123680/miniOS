/**
 * scheduler.c implements a simple process scheduler for the shell.
 * It supports multiple scheduling policies including First-Come-First-Served
 * (FCFS), Shortest Job First (SJF), Round Robin (RR), and SJF with aging
 * (AGING). The scheduler uses the ready queue to manage processes and their
 * PCBs.
 */
#include "scheduler.h"
#include "../interpreter/interpreter.h"
#include "../log/log.h"
#include "../shell/shell.h"
#include "../stats/stats.h"
#include "../shellmemory/codestore.h"
#include "../shellmemory/page.h"
#include "pcb.h"
#include "ready_queue.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define A2_RR_QUANTUM 2    // time slice for RR scheduling
#define A2_AGING_QUANTUM 1 // time slice for AGING scheduling
#define NO_QUANTUM -1      // indicates no time quantum (non-preemptive)
#define AGE_DECR 1         // amount to decrease score for aging
#define RR30_QUANTUM 30    // time slice for RR30 scheduling
#define TAG &SCHEDULER     // for logging
#define PAGE_FAULT_MESSAGE "Page fault!\n"
#define STATS_REPORT_INTERVAL 3

static int stats_instruction_counter = 0;

/**
 * Initializes a scheduler with the specified policy and ready queue.
 * Allocates memory for the scheduler structure and sets its policy and ready
 * queue. Returns a pointer to the initialized scheduler, or NULL on failure.
 */
scheduler *scheduler_init(POLICIES policy, ready_queue *rq) {
  logd(TAG, ERROR, "Initializing scheduler.\n");
  scheduler *scheduler = malloc(sizeof(scheduler));
  if (scheduler == NULL) {
    logd(TAG, INFO, "Failed to allocate memory for scheduler\n");
    return NULL;
  }

  scheduler->policy = policy;
  scheduler->rq = rq;
  if (policy == RR) {
    scheduler->quantum = A2_RR_QUANTUM; // set quantum for RR
  } else if (policy == AGING) {
    scheduler->quantum = A2_AGING_QUANTUM; // set quantum for AGING
  } else if (policy == RR30) {
    scheduler->quantum = RR30_QUANTUM; // set quantum for RR30
  } else {                             // non-preemptive policies
    scheduler->quantum = NO_QUANTUM;   // no quantum
  }
  logd(TAG, ERROR, "Scheduler creation successful.\n");
  return scheduler;
}

// forward declarations
void FCFS_schedule(scheduler *scheduler);
void SJF_schedule(scheduler *scheduler);
void RR_schedule(scheduler *scheduler);
void AGING_schedule(scheduler *scheduler);
void proc_exec(PCB *pcb, scheduler *scheduler);
void A3_proc_exec(PCB *pcb, scheduler *scheduler);
void free_scheduler(scheduler *scheduler);
void stats_tick();

/**
 * Schedules processes in the queue based on the scheduler's policy.
 * Calls the appropriate scheduling function based on the policy set in the
 * scheduler structure. After scheduling is complete, it frees the scheduler.
 */
void schedule(scheduler *scheduler) {
  logd(TAG, INFO, "Scheduling processes with policy: %d\n", scheduler->policy);
  logd(TAG, ERROR, "Ready queue size: %d\n", scheduler->rq->size);
  switch (scheduler->policy) {
  case FCFS:
    FCFS_schedule(scheduler);
    break;
  case SJF:
    SJF_schedule(scheduler);
    break;
  case RR:
    RR_schedule(scheduler);
    break;
  case AGING:
    AGING_schedule(scheduler);
    break;
  case RR30:
    RR_schedule(scheduler);
    break;
  case ERR:
    logd(TAG, INFO, "FATAL: Cannot schedule with ERR policy\n");
    break;
  }
  logd(TAG, INFO, "Starting cleanup\n");
  free_scheduler(scheduler);
}

/**
 * First-Come-First-Served scheduling algorithm.
 * Dequeues each PCB from the ready queue in order and executes it to
 * completion before moving to the next PCB.
 * Does deep clean up on the scheduler after all PCBs have been executed.
 */
void FCFS_schedule(scheduler *scheduler) {
  logd(TAG, INFO, "Starting FCFS scheduling\n");

  // non-preemptive scheduling
  // iterate through all PCBs in the ready queue one by one
  while (scheduler->rq->size > 0) {
    PCB *pcb = dequeue(scheduler->rq);
    if (pcb == NULL) {
      logd(TAG, INFO, "FATAL: NULL PCB in a non empty queue\n");
      exit(1);
    }
    logd(TAG, ERROR, "Scheduling PCB with PID %d\n", pcb->pid);
    // execute the process
    proc_exec(pcb, scheduler);
  }
  // scheduling complete, start cleanup
  logd(TAG, INFO, "FCFS scheduling complete\n");
}

/**
 * Shortest Job First scheduling algorithm. Assumes that the ready queue is
 * already sorted by length of the PCBs. Dequeues each PCB from the ready queue
 * in order of shortest length first and executes it to completion before moving
 * to the next PCB.
 */
void SJF_schedule(scheduler *scheduler) {
  logd(TAG, INFO, "Starting SJF scheduling\n");

  // non-preemptive SJF scheduling
  // iterate through all PCBs in the ready queue one by one
  // Ready queue should already be sorted by length
  while (scheduler->rq->size > 0) {
    logd(TAG, ERROR, "Ready queue size: %d.\n", scheduler->rq->size);
    PCB *pcb = dequeue(scheduler->rq);
    if (pcb == NULL) { // sanity check
      logd(TAG, INFO, "FATAL: NULL PCB in a non empty queue\n");
      exit(1);
    }
    logd(TAG, ERROR, "Scheduling PCB with PID %d\n", pcb->pid);
    // execute the process
    proc_exec(pcb, scheduler);
    // free the PCB after execution
    logd(TAG, INFO, "PCB with PID %d completed and freed\n", pcb->pid);
  }
  logd(TAG, INFO, "SJF scheduling complete\n");
}

/**
 * Round Robin scheduling algorithm.
 * Dequeues each PCB from the ready queue in order and executes it for a
 * selected time quantum, set to 2 instructions. If the PCB is not
 * finished after its time slice, it is re-enqueued at the end of the ready
 * queue. This continues until all PCBs have been fully executed.
 */
void RR_schedule(scheduler *scheduler) {
  logd(TAG, INFO, "Starting RR scheduling\n");

  // preemptive scheduling, time slice each two instructions
  // continue until all PCBs are done
  while (scheduler->rq->size > 0) {
    PCB *pcb = dequeue(scheduler->rq);
    if (pcb == NULL) { // sanity check
      logd(TAG, INFO, "FATAL: NULL PCB in a non empty queue\n");
      exit(1);
    }
    logd(TAG, ERROR, "Scheduling PCB with PID %d\n", pcb->pid);
    // execute the process with a time slice
    A3_proc_exec(pcb, scheduler);
  }
  logd(TAG, INFO, "RR scheduling complete\n");
}

/**
 * Aging scheduling algorithm.
 * Preemptive SJF with time quantum and aging mechanism to prevent starvation.
 * Deques PCB from the ready queue, executes it for a time quantum, 1
 * instruction. Age all other PCBs in the queue by decreasing their score, score
 * is non negative. Re-enqueues the running PCB if not finished. Continues until
 * all PCBs are done.
 */
void AGING_schedule(scheduler *scheduler) {
  logd(TAG, INFO, "Starting AGING scheduling\n");
  // preemptive SJF with aging and time quantum of 1 instruction
  while (scheduler->rq->size > 0) {
    PCB *pcb = dequeue(scheduler->rq);
    if (pcb == NULL) { // sanity check
      logd(TAG, INFO, "FATAL: NULL PCB in a non empty queue\n");
      exit(1);
    }
    logd(TAG, ERROR, "Scheduling PCB with PID %d, score %d\n", pcb->pid,
         pcb->score);
    // execute the process
    proc_exec(pcb, scheduler);
  }
  logd(TAG, INFO, "AGING scheduling complete\n");
}

/**
 * Executes a process through the paged memory path.
 */
void A3_proc_exec(PCB *pcb, scheduler *scheduler) {
  logd(TAG, INFO, "Executing process with PID %d\n", pcb->pid);
  CodeBlock *code_block = pcb->code_block;
  log_page_table(pcb);
  logd(TAG, ERROR, "PC: %d, Length: %d\n", pcb->pc, pcb->length);

  int instructions_executed = 0;
  // execute instructions starting from PC
  for (pcb->pc; pcb->pc < pcb->length; pcb->pc++) {
    if (scheduler->quantum != NO_QUANTUM &&
        instructions_executed >= scheduler->quantum) {
      // timer traps, check scheduling policy
      // POLICY = RR || RR30, return running PCB to ready queue. Reliquish CPU.
      if (scheduler->policy == RR || scheduler->policy == RR30) {
        logd(TAG, INFO, "Time slice of %d instructions reached for PID %d\n",
             scheduler->quantum, pcb->pid);
        // PC incremented in for loop
        enqueue(scheduler->rq, pcb);
        return;
      }
      // POLICY = AGING, age other PCBs and re-enqueue running PCB.
      // Reliquish CPU.
      else if (scheduler->policy == AGING) {
        logd(TAG, INFO,
             "Aging time slice of %d instructions reached for PID %d\n",
             scheduler->quantum, pcb->pid);
        // Age all other PCBs in the queue
        ready_queue_age(scheduler->rq, AGE_DECR);

        // Re-enqueue the current PCB
        // check if the running PCB is still the lowest score
        // in case of tie, chose the running PCB
        PCB *front = ready_queue_peek(scheduler->rq);
        if (front != NULL) {
          logd(TAG, ERROR, "front score %d, running score %d\n", front->score,
               pcb->score);
          if (pcb->score <= front->score) { // still lowest score
            logd(TAG, ERROR,
                 "Running PCB with PID %d has lower or equal score than front "
                 "PCB with PID %d.\n",
                 pcb->pid, front->pid);
            logd(
                TAG, ERROR,
                "Re-enqueuing running PCB with PID %d at top of ready queue.\n",
                pcb->pid);
            ready_queue_insert_top(scheduler->rq, pcb);
            return;
          }
          // front has lower score, enqueue normally
          enqueue(scheduler->rq, pcb);
          return;
        }
        // queue empty after aging, re-enqueue running PCB
        enqueue(scheduler->rq, pcb);
        return;
      }
    }

    // normal instruction execution
    int cur_line = code_block->start_line + pcb->pc;
    logd(TAG, ERROR, "Fetching line #%d in memory\n", cur_line);
    if (cur_line > code_block->end_line) {
      // out of range check
      logd(TAG, INFO,
           "Fatal: codeStore management failure. Execution past code block "
           "range. Exiting ...\n ",
           pcb->pid);
      exit(1);
    }
    // fetch the next instruction and execute
    char *line = malloc(sizeof(char) * MAX_LINE_LENGTH);
    PAGE_STATUS status = page_fetch_line(pcb, pcb->pc, line);
    // check for page fault
    if (status == PAGE_FAULT) {
      logd(TAG, INFO, "Page fault occurred for PID %d at page %d\n", pcb->pid,
           pcb->pc / PAGE_SIZE);
      page_fault_handler(pcb, pcb->pc / PAGE_SIZE);
      // enqueue the PCB back to the ready queue, reliquish CPU
      enqueue(scheduler->rq, pcb);
      return;
    } else if (status == PAGE_ERR) {
      logd(TAG, INFO, "FATAL: Error fetching page for PID %d. Exiting...\n",
           pcb->pid);
      exit(1);
    }

    logd(TAG, ERROR, "PID %d executing instruction #%d: %s", pcb->pid, pcb->pc,
         line);
    parseInput(line);
    instructions_executed++;
    stats_tick();
  }
  logd(TAG, INFO, "Process with PID %d completed execution\n", pcb->pid);
  // process complete, clean up
  free_pcb(pcb);
}

/**
 * Executes the process represented by the given PCB according to the scheduling
 * policy. Fetches and interprets each line of code in the PCB's code block
 * sequentially based on the program counter.
 */
void proc_exec(PCB *pcb, scheduler *scheduler) {
  logd(TAG, INFO, "Executing process with PID %d\n", pcb->pid);
  CodeBlock *code_block = pcb->code_block;
  display_code_range(code_block);

  int instructions_executed = 0;
  // execute instructions starting from PC
  for (pcb->pc; pcb->pc < pcb->length; pcb->pc++) {
    if (scheduler->quantum != NO_QUANTUM &&
        instructions_executed >= scheduler->quantum) {
      // timer traps, check scheduling policy
      // POLICY = RR || RR30, return running PCB to ready queue. Reliquish CPU.
      if (scheduler->policy == RR || scheduler->policy == RR30) {
        logd(TAG, INFO, "Time slice of %d instructions reached for PID %d\n",
             scheduler->quantum, pcb->pid);
        // PC incremented in for loop
        enqueue(scheduler->rq, pcb);
        return;
      }
      // POLICY = AGING, age other PCBs and re-enqueue running PCB.
      // Reliquish CPU.
      else if (scheduler->policy == AGING) {
        logd(TAG, INFO,
             "Aging time slice of %d instructions reached for PID %d\n",
             scheduler->quantum, pcb->pid);
        // Age all other PCBs in the queue
        ready_queue_age(scheduler->rq, AGE_DECR);

        // Re-enqueue the current PCB
        // check if the running PCB is still the lowest score
        // in case of tie, chose the running PCB
        PCB *front = ready_queue_peek(scheduler->rq);
        if (front != NULL) {
          logd(TAG, ERROR, "front score %d, running score %d\n", front->score,
               pcb->score);
          if (pcb->score <= front->score) { // still lowest score
            logd(TAG, ERROR,
                 "Running PCB with PID %d has lower or equal score than front "
                 "PCB with PID %d.\n",
                 pcb->pid, front->pid);
            logd(
                TAG, ERROR,
                "Re-enqueuing running PCB with PID %d at top of ready queue.\n",
                pcb->pid);
            ready_queue_insert_top(scheduler->rq, pcb);
            return;
          }
          // front has lower score, enqueue normally
          enqueue(scheduler->rq, pcb);
          return;
        }
        // queue empty after aging, re-enqueue running PCB
        enqueue(scheduler->rq, pcb);
        return;
      }
    }

    // normal instruction execution
    int cur_line = code_block->start_line + pcb->pc;
    logd(TAG, ERROR, "Fetching line #%d in memory\n", cur_line);
    if (cur_line > code_block->end_line) {
      // out of range check
      logd(TAG, INFO,
           "Fatal: codeStore management failure. Execution past code block "
           "range. Exiting ...\n ",
           pcb->pid);
      exit(1);
    }

    // fetch the next instruction and execute
    char *line = disk_fetch_line(code_block->start_line + pcb->pc);
    if (line == NULL) { // fetch line failed
      logd(TAG, INFO, "Failed to fetch line\n");
      logd(TAG, ERROR, "PID %d failed to execute instruction #%s", pcb->pid,
           pcb->pc);
      continue;
    }
    logd(TAG, ERROR, "PID %d executing instruction #%d: %s", pcb->pid, pcb->pc,
         line);
    parseInput(line);
    instructions_executed++;
    stats_tick();
  }
  logd(TAG, INFO, "Process with PID %d completed execution\n", pcb->pid);
  // process complete, clean up
  free_pcb(pcb);
}

/**
 * Frees the memory allocated for the scheduler and deep frees its ready queue.
 */
void free_scheduler(scheduler *scheduler) {
  if (scheduler != NULL) {
    reset_code_store(); // reset code store after scheduling
    if (scheduler->rq != NULL) {
      queue_deep_free(scheduler->rq);
    }
    free(scheduler);
    scheduler = NULL; // prevent double-free
  }
  init_paging(); // reset paging system after scheduling
}

void stats_tick() {
  stats_instruction_counter++;
  if (stats_instruction_counter >= STATS_REPORT_INTERVAL) {
    stats_instruction_counter = 0;
    stats_periodic_print_if_enabled();
  }
}

/**
 * Returns the policy in enum POLICIES according to the string given.
 * Returns ERR if given unknown policy.
 */
POLICIES str_to_POLICIES(char *str) {
  logd(TAG, ERROR, "Parsing %s.\n", str);
  if (strcmp(str, "FCFS") == 0) {
    return FCFS;
  } else if (strcmp(str, "SJF") == 0) {
    return SJF;
  } else if (strcmp(str, "RR") == 0) {
    return RR;
  } else if (strcmp(str, "AGING") == 0) {
    return AGING;
  } else if (strcmp(str, "RR30") == 0) {
    return RR30;
  } else {
    return ERR;
  }
}
