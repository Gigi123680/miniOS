#pragma once
#include "../log/log.h"
#include "pcb.h"
#include "scheduler.h"

/**
 * Flag to indicate the type of ready queue.
 * FIFO for FCFS and RR scheduling, and PQ for SJF scheduling.
 */
typedef enum { FIFO, PQ, QueueType_ERROR } QueueType;

/**
 * Comparator types for priority queue ordering.
 * none: no comparison (FIFO and RR)
 * length: compare by length (for SJF)
 * score: compare by score (for AGING)
 */
typedef enum { none, length, score, Comparator_ERROR } Comparator;

/**
 * Ready queue structure.
 * Contains an array of PCBs, the type of the queue (FIFO or Priority Queue),
 * the comparator used for ordering, the current size, and the capacity of the
 * queue. NULL pointer indicates an empty slot in the queue.
 */
typedef struct ready_queue {
  PCB **queue;
  QueueType type;
  Comparator comparator;
  int size;     // current number of PCBs in the queue
  int capacity; // maximum capacity of the queue
} ready_queue;

// Initializes a ready queue of the specified type (FIFO or PQ) with the given
// comparator.
ready_queue *queue_init(QueueType type, Comparator comparator);

// Enqueues a PCB into the ready queue according to the queue type.
bool enqueue(ready_queue *q, PCB *pcb);

// Dequeues a PCB from the front of the ready queue.
PCB *dequeue(ready_queue *q);

// Frees the memory allocated for the ready queue.
void queue_free(ready_queue *q);

// Frees the memory allocated for the ready queue and deeply frees its PCBs.
void queue_deep_free(ready_queue *q);

// Converts a scheduling policy to the corresponding QueueType.
QueueType POLICY_to_QueueType(POLICIES policy);

// Converts a scheduling policy to the corresponding Comparator.
Comparator POLICY_to_Comparator(POLICIES policy);

// Ages all PCBs in the ready queue by decreasing their score.
void ready_queue_age(ready_queue *q, int age_dec);

// Inserts a PCB at the top of the ready queue, shifting all other PCBs down.
// return true if successful, false otherwise (failed to expand).
bool ready_queue_insert_top(ready_queue *q, PCB *pcb);

// Peeks at the PCB at the front of the ready queue without dequeuing it.
PCB *ready_queue_peek(ready_queue *q);

// Displays the current spots in the ready queue for debugging.
void display_spots(ready_queue *q);