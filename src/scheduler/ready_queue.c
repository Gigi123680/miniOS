/**
 * ready_queue.c implements a simple ready queue system for process scheduling.
 * The ready queue can operate in FIFO mode for FCFS and RR scheduling,
 * or in Priority Queue mode for SJF or AGING scheduling.
 * The queue is dynamic and can expand its capacity as needed.
 * It supports basic operations like enqueueing and dequeueing PCBs. As well as
 * other utility functions. Cleanup functions are provided to free allocated
 * memory.
 */
#include "ready_queue.h"
#include "../log/log.h"
#include "../scheduler/scheduler.h"
#include "pcb.h"
#include <stdio.h>
#include <stdlib.h>

#define INIT_QUEUE_SIZE 3 // initial capacity of the ready queue
#define TAG &READY_QUEUE  // for logging

// forward declarations
void display_spots(ready_queue *q);
bool queue_expand(ready_queue *q);
void enqueue_bubble_up(ready_queue *q, int index);

/**
 * Initializes a ready queue of the specified type (FIFO or PQ).
 * Allocates memory for the ready queue structure and initializes the metadata.
 * Returns a pointer to the initialized ready queue, or NULL on failure.
 */
ready_queue *queue_init(QueueType type, Comparator comparator) {
  if (type == QueueType_ERROR || comparator == Comparator_ERROR) {
    logd(TAG, INFO, "Cannot initialize ready queue with error type\n");
    return NULL;
  }

  ready_queue *q = malloc(sizeof(ready_queue));
  if (q == NULL) {
    logd(TAG, INFO,
         "FATAL: Failed to allocate memory for ready queue. Exiting...\n");
    exit(1);
  }
  q->queue = malloc(INIT_QUEUE_SIZE * sizeof(PCB *));
  if (q->queue == NULL) {
    logd(TAG, INFO,
         "FATAL: Failed to allocate memory for ready queue PCB array. "
         "Exiting...\n");
    free(q);
    exit(1);
  }

  // initialize all PCB pointers to NULL to indicate they are empty
  for (int i = 0; i < INIT_QUEUE_SIZE; i++) {
    q->queue[i] = NULL;
  }
  q->type = type;
  q->comparator = comparator;
  q->size = 0;
  q->capacity = INIT_QUEUE_SIZE;

  logd(TAG, INFO, "Ready queue initialized\n");
  display_spots(q);
  return q;
}

/**
 * Enqueues a PCB into the ready queue according to the queue type.
 * If full, attempts to expand the queue.
 * Returns true on success, false on failure.
 */
bool enqueue(ready_queue *q, PCB *pcb) {
  logd(TAG, ERROR, "Enqueuing PCB with PID %d into ready queue\n", pcb->pid);
  display_spots(q);

  bool found_slot = false;
  int i = 0;
  for (i; i < q->capacity; i++) {
    if (q->queue[i] == NULL) { // empty slot found
      logd(TAG, ERROR, "Found empty slot %d. Loading PCB with PID %d\n", i,
           pcb->pid);
      q->queue[i] = pcb;
      found_slot = true;
      break;
    }
    logd(TAG, ERROR, "Spot %d has PCB with PID %d.\n", i, q->queue[i]->pid);
  }

  // try to expand if current queue full
  if (!found_slot) {
    logd(TAG, ERROR, "Failed to enqueue PCB: ready queue is full\n");
    logd(TAG, ERROR, "Attempting to expand ready queue...\n");
    if (queue_expand(q)) { // expansion successful
      logd(TAG, INFO, "Ready queue expanded successfully. Enqueuing PCB.\n");
      if (i != q->size) { // sanity check
        logd(TAG, INFO,
             "Warning: PCB enqueued at index %d instead of expected index %d\n",
             q->size, i);
      }
      // add PCB to first new slot
      q->queue[q->size] = pcb;
      found_slot = true;
    } else { // expansion failed
      logd(TAG, ERROR, "Ready queue expansion failed. Cannot enqueue PCB.\n");
      return false;
    }
  }

  // sanity check
  if (!found_slot) {
    logd(TAG, INFO,
         "Fatal error: Unable to enqueue PCB despite successful expansion. "
         "Exiting...\n");
    exit(1);
  }

  // bubble up if priority queue
  if (q->type == PQ) {
    enqueue_bubble_up(q, i);
  }

  // increment size
  q->size++;

  logd(TAG, ERROR, "PCB with PID %d enqueued successfully.\n", pcb->pid);
  display_spots(q);
  return true;
}

/**
 * Expands the ready queue by doubling its capacity.
 * Returns true on success, false on failure.
 */
bool queue_expand(ready_queue *q) {
  int new_cap = q->capacity * 2;
  PCB **new_queue = realloc(q->queue, new_cap * sizeof(PCB *));
  if (new_queue == NULL) {
    logd(TAG, INFO, "Failed to expand ready queue\n");
    return false;
  }
  q->queue = new_queue;
  q->capacity = new_cap;
  // Copy over old elements is done by realloc
  // Freeing old queue done by realloc

  // Initialize new slots to NULL
  for (int i = q->size; i < new_cap; i++) {
    q->queue[i] = NULL;
  }

  logd(TAG, ERROR, "Ready queue expanded to capacity %d\n", new_cap);
  return true;
}

/**
 * Helper function to bubble up the newly added PCB to its correct position
 * in the priority queue based on the comparator (length or score).
 * Assumes that the queue is already sorted before the new PCB was added.
 * The index parameter is the index of the newly added PCB.
 */
void enqueue_bubble_up(ready_queue *q, int index) {
  logd(TAG, ERROR, "Bubbling up PCB with PID %d at index %d\n",
       q->queue[index]->pid, index);
  display_spots(q);

  // Bubble up the newly added PCB to its correct position
  if (q->comparator == length) { // SJF, use length to compare
    logd(TAG, ERROR, "Using length comparator for bubbling up\n");
    while (index > 0 && q->queue[index]->length < q->queue[index - 1]->length) {
      // swap
      logd(TAG, ERROR,
           "Swapping PCB with PID %d (length %d) with PCB with PID %d (length "
           "%d)\n",
           q->queue[index]->pid, q->queue[index]->length,
           q->queue[index - 1]->pid, q->queue[index - 1]->length);
      PCB *temp = q->queue[index - 1];
      q->queue[index - 1] = q->queue[index];
      q->queue[index] = temp;
      index--;
    }
  } else if (q->comparator == score) { // AGING, use score to compare
    logd(TAG, ERROR, "Using score comparator for bubbling up\n");
    while (index > 0) {
      if (q->queue[index]->score > q->queue[index - 1]->score) {
        break; // correct position found
      }
      if (q->queue[index]->score == q->queue[index - 1]->score) {
        // tie-breaker: older PCB (smaller PID) has higher priority
        if (q->queue[index]->pid > q->queue[index - 1]->pid) {
          break; // correct position found
        }
      }
      // swap
      logd(TAG, ERROR,
           "Swapping PCB with PID %d (score %d) with PCB with PID %d (score "
           "%d)\n",
           q->queue[index]->pid, q->queue[index]->score,
           q->queue[index - 1]->pid, q->queue[index - 1]->score);
      PCB *temp = q->queue[index - 1];
      q->queue[index - 1] = q->queue[index];
      q->queue[index] = temp;
      index--;
    }
  }

  logd(TAG, ERROR, "Bubble up complete. PCB with PID %d at index %d\n",
       q->queue[index]->pid, index);
  display_spots(q);
}

/**
 * Dequeues a PCB from the front of the ready queue.
 * Returns a pointer to the dequeued PCB, or NULL if the queue is empty.
 */
PCB *dequeue(ready_queue *q) {
  logd(TAG, ERROR, "Dequeuing PCB from ready queue\n");
  display_spots(q);

  if (q->queue[0] == NULL) {
    logd(TAG, INFO, "Failed to dequeue PCB: ready queue is empty\n");
    return NULL;
  }

  PCB *pcb = q->queue[0];
  // shift all other PCBs forward
  for (int i = 1; i < q->size; i++) {
    q->queue[i - 1] = q->queue[i];
  }

  q->queue[q->size - 1] = NULL; // mark last slot as empty
  q->size--;

  logd(TAG, ERROR, "Dequeued PCB with PID %d from ready queue\n", pcb->pid);
  display_spots(q);
  return pcb;
}

/**
 * Frees the memory allocated for the ready queue.
 */
void queue_free(ready_queue *q) {
  if (q == NULL) {
    return;
  }
  free(q);
  q = NULL; // Set the pointer to NULL to avoid double-free
}

/**
 * Deep frees the ready queue and all PCBs contained within it.
 */
void queue_deep_free(ready_queue *q) {
  logd(TAG, ERROR, "Freeing queue.\n");
  for (int i = 0; i < q->size; i++) {
    if (q->queue[i] != NULL) {
      free_pcb(q->queue[i]); // Free each PCB
    }
  }
  free(q);
  q = NULL; // Set the pointer to NULL to avoid double-free
}

/**
 * Converts a scheduling policy to the corresponding QueueType.
 */
QueueType POLICY_to_QueueType(POLICIES policy) {
  switch (policy) {
  case FCFS:
    return FIFO;
  case RR:
    return FIFO;
  case SJF:
    return PQ;
  case AGING:
    return PQ;
  case RR30:
    return FIFO;
  default:
    logd(TAG, INFO, "Unknown policy, unable to convert to QueueType.\n");
    return QueueType_ERROR;
  }
}

/**
 * Converts a scheduling policy to the corresponding Comparator.
 */
Comparator POLICY_to_Comparator(POLICIES policy) {
  switch (policy) {
  case FIFO:
    return none;
  case RR:
    return none;
  case SJF:
    return length;
  case AGING:
    return score;
  case RR30:
    return none;
  default:
    logd(TAG, INFO, "Unknown policy, unable to convert to Comparator.\n");
    return Comparator_ERROR;
  }
}

/**
 * Logs (ERROR) the entire ready queue, showing the occupancy status of each
 * spot.
 */
void display_spots(ready_queue *q) {
  logd(TAG, ERROR, "Ready Queue Spots: ");
  for (int i = 0; i < q->capacity; i++) {
    if (q->queue[i] == NULL) {
      logd_plain(TAG, ERROR, "Spot %d: EMPTY.", i);
    } else {
      logd_plain(TAG, ERROR, "Spot %d: PCB with PID %d.", i, q->queue[i]->pid);
    }
  }
  logd_plain(TAG, ERROR, "\n");
}

/**
 * Ages all PCBs in the ready queue by decreasing their score.
 * The age_dec parameter specifies the amount to decrease each PCB's score by.
 * Used for AGING scheduling to prevent starvation.
 */
void ready_queue_age(ready_queue *q, int age_dec) {
  logd(TAG, ERROR, "Aging all PCBs in ready queue by %d\n", age_dec);
  display_spots(q);
  for (int i = 0; i < q->size; i++) {
    if (q->queue[i] != NULL) { // sanity check
      if (q->queue[i]->score > 0) {
        q->queue[i]->score -= age_dec;
      }
      logd(TAG, ERROR, "PCB with PID %d aged to score %d\n", q->queue[i]->pid,
           q->queue[i]->score);
      continue;
    }
    logd(TAG, INFO,
         "FATAL: NULL PCB found at populated index %d during aging. "
         "Exiting...\n",
         i);
    exit(1);
  }
}

/**
 * Inserts a PCB at the top of the ready queue, shifting all other PCBs down.
 * Returns true if successful, false otherwise (failed to expand).
 */
bool ready_queue_insert_top(ready_queue *q, PCB *pcb) {
  logd(TAG, ERROR, "Inserting PCB with PID %d at top of ready queue\n",
       pcb->pid);
  display_spots(q);

  // check for space and expand if needed
  if (q->size == q->capacity) {
    logd(TAG, ERROR, "Ready queue full, expanding before inserting at top\n");
    if (!queue_expand(q)) {
      logd(TAG, INFO,
           "Failed to expand ready queue, cannot insert PCB at top\n");
      return false;
    }
  }

  // shift all PCBs down by one
  for (int i = q->size; i > 0; i--) {
    q->queue[i] = q->queue[i - 1];
  }
  q->queue[0] = pcb; // insert at top
  q->size++;
  return true;
}

/**
 * Peeks at the PCB at the front of the ready queue without dequeuing it.
 * Returns a pointer to the PCB, or NULL if the queue is empty.
 */
PCB *ready_queue_peek(ready_queue *q) {
  if (q->size == 0) {
    logd(TAG, INFO, "Ready queue is empty, cannot peek\n");
    return NULL;
  }
  logd(TAG, ERROR,
       "Peeking at PCB with PID %d, score %d at front of ready queue\n",
       q->queue[0]->pid, q->queue[0]->score);
  return q->queue[0];
}