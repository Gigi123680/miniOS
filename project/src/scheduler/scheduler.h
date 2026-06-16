#pragma once
#include "pcb.h"

// forward declaration of ready_queue
typedef struct ready_queue ready_queue;

// Policies for the scheduler
typedef enum { FCFS, SJF, RR, AGING, RR30, ERR } POLICIES;

// time slicing quantum type
typedef int quantum_t;

// Scheduler structure
// Contains the ready queue and the scheduling policy
typedef struct scheduler {
  ready_queue *rq;
  POLICIES policy;
  quantum_t quantum; // time slice for RR scheduling
} scheduler;

// Initializes a scheduler with the specified policy and ready queue.
scheduler *scheduler_init(POLICIES policy, ready_queue *rq);

// Schedules processes in the queue based on the scheduler's policy.
void schedule(scheduler *scheduler);

// Frees the memory allocated for the scheduler and its ready queue.
void free_scheduler(scheduler *scheduler);

// Converts a string to the corresponding POLICIES enum value.
// Returns ERR if the string does not match any known policy.
POLICIES str_to_POLICIES(char *str);