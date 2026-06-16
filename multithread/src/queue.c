/* queue.c */
#include "queue.h"
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>

#define log(msg, ...) fprintf(stderr, msg, ##__VA_ARGS__)

/**
 * This function initializes and returns a pointer to a new queue structure.
 * It initializes every element of the queue struct (mutex, sem, head, tail).
 * Freeing the queue in case of failure is handled within this function (no
 * memory leaks). Returns NULL if any initialization step fails. Else returns
 * pointer to the newly created queue.
 */
struct queue *make_queue() {
  // Allocate memory for the queue
  struct queue *q = malloc(sizeof(struct queue));
  if (!q) { // failed to allocate memory for queue
    printf("Memory allocation failed\n");
    return NULL; // return NULL as main.c has a safety check for !q
  }

  // Initialize mutex
  if (pthread_mutex_init(&q->mutex, NULL) != 0) { // pthread_mutex_init failed
    printf("Mutex initialization failed\n");
    free(q); // free the allocated memory for queue
    return NULL;
  }

  // Initialize semaphore
  if (sem_init(&q->sem, 0, 0) != 0) { // sem_init failed
    printf("Semaphore initialization failed\n");
    pthread_mutex_destroy(&q->mutex);
    free(q); // free the allocated memory for queue
    return NULL;
  }

  // Initialize head and tail (to NULL for an empty queue)
  q->head = NULL;
  q->tail = NULL;

  // Everything succeeded, return the newly created queue
  return q;
}

/*
 * This function adds an item to the end of the queue.
 * It needs to allocate memory for a new node to hold the item. If malloc fails,
 * it prints an error and exits the program as there is no way to recover from
 * this error (no memory left). Errors in the middle of the operation (like
 * enqueue()) are dangerous vs initalization functions like make_queue() where
 * nothing has been modified yet, so we exit the program to avoid inconsistent
 * queue state. Before modifying the queue (critical section), it locks the
 * mutex. After modifying the queue, it unlocks the mutex. When it adds the new
 * node to the queue, the new node becomes the new tail of the queue (part of
 * FIFO behavior). When finished modifying the queue, at the end, it increments
 * the semaphore to signal that a new item is available to be consumed.
 */
void enqueue(struct queue *q, void *item) {
  if (!q) { // check for if no queue provided
    return;
  }

  // Allocate memory for new node
  queue_node_t *new_node = malloc(sizeof(queue_node_t));
  if (!new_node) { // failed to allocate memory for new node (OS cant give you
                   // more memory) -> end program as there is nothing in main or
                   // other functions to handle this failure. No free(new_node)
                   // needed as there is no allocated memory to free
    fprintf(stderr, "Memory allocation error for new node\n");
    exit(EXIT_FAILURE);
  }

  // Initialize new node
  new_node->next = NULL;
  new_node->prev = NULL;
  new_node->item = item;

  /*
   * Lock the mutex before modifying the queue (critical section).
   * If no one has lock, it takes lock and returns 0. If some other thread has
   * lock, it blocks until the mutex is available. If locking fails (does not
   * return 0), free any memory allocated for new node and exit program with
   * failure.
   */
  if (pthread_mutex_lock(&q->mutex) != 0) {
    fprintf(stderr, "Mutex lock failed in enqueue\n");
    free(new_node); // free the allocated memory for new node
    exit(EXIT_FAILURE);
  }

  // Add new node to the queue
  if (q->head == NULL && q->tail == NULL) {
    // queue is empty. New node becomes both head and tail
    // (only node in queue)
    q->head = q->tail = new_node;
  } else {
    // queue is not empty. Add new node to the end of the queue
    // (FIFO = add to tail, dequeue from head)
    new_node->prev = q->tail;
    q->tail->next = new_node;
    q->tail = new_node; // update tail to the new node
  }

  /*
   * Unlock the mutex when done modifying the queue (end of critical section).
   * If unlocking fails (does not return 0), exit program with failure.
   * Queue is a shared resource, at this point the new item has been added, dont
   * need to free it here because we are only exiting from some process, there
   * could be other process still running.
   * If unlock returns 0, it releases the mutex so other threads can access the
   * queue.
   */
  if (pthread_mutex_unlock(&q->mutex) != 0) {
    fprintf(stderr, "Mutex unlock failed in enqueue\n");
    exit(EXIT_FAILURE);
  }

  // Increment the semaphore to signal that a new item is available to be
  // consumed
  if (sem_post(&q->sem) != 0) { // sem_post failed
    fprintf(stderr, "Semaphore post failed in enqueue\n");
    exit(EXIT_FAILURE);
  }
}

/**
 * This function removes and returns an item from the front of the queue.
 * Using semaphore to wait until an item is available to be consumed.
 * dequeue() blocks when the queue is empty until a producer adds an item.
 * A critical section is protected by the queue mutex to ensure thread safety
 * when modifying the queue. The item from the head node is returned, and the
 * head pointer is updated to the next node. If the queue becomes empty after
 * dequeuing, both head and tail pointers are set to NULL. The memory for the
 * dequeued node is freed to prevent memory leaks.
 */
void *dequeue(struct queue *q) {
  if (!q) { // Null queue pointer
    log("Input queue is NULL in dequeue.\n");
    return NULL;
  }

  if (sem_wait(&q->sem) != 0) {
    // sem wait takes care of blocking until an item is available
    log("Semaphore wait failed in dequeue.\n");
    exit(EXIT_FAILURE);
  }

  // Enter critical section
  if (pthread_mutex_lock(&q->mutex) != 0) {
    // attempt to acquire lock
    // in case of failure, exit program
    log("Mutex lock failed in dequeue.\n");
    exit(EXIT_FAILURE);
  }

  // Remove node
  queue_node_t *node = q->head;
  if (!node) { // Sanity check, semaphore should prevent this
    log("SANITY: Empty queue after semaphore wait in dequeue.\n");
    pthread_mutex_unlock(&q->mutex); // release lock before exit
    exit(EXIT_FAILURE);
  }
  void *item = node->item;
  // Update queue pointers
  if (q->head == q->tail) {
    // Only one item in queue
    q->head = NULL;
    q->tail = NULL;
  } else {
    // More than one item, no need to update tail
    q->head = node->next;
    q->head->prev = NULL;
  }
  free(node); // Free memory allocated for the dequeued node
  // Exit critical section
  if (pthread_mutex_unlock(&q->mutex) != 0) {
    // release lock
    // in case of failure, exit program
    log("Mutex unlock failed in dequeue.\n");
    exit(EXIT_FAILURE);
  }

  return item;
}

/*
This function destroys the queue and frees all associated resources.
It first locks the mutex to ensure no other threads are accessing the queue
while it is being destroyed. It then traverses the queue and frees each node.
After freeing all nodes, it unlocks and destroys the mutex and semaphore.
At the end, it frees the memory allocated for the queue structure itself.
If any operation fails (locking, unlocking, destroying mutex/semaphore), it
prints an error message and exits the program to avoid inconsistent state.
*/
void destroy_queue(struct queue *q) {
  if (!q) { // no queue provided
    return;
  }

  /*
  Lock the mutex before destroying the queue so that other threads cant access
  it while we are destroying it. If no one has lock, it takes lock and returns
  0. If some other thread has lock, it blocks until the mutex is available. If
  locking fails (does not return 0), free any memory allocated for new node and
  exit program with failure.
  */

  if (pthread_mutex_lock(&q->mutex) != 0) {
    fprintf(stderr, "Mutex lock failed in destroy_queue\n");
    exit(EXIT_FAILURE);
  }

  queue_node_t *current = q->head; // start from head of the queue
  while (current != NULL) {        // traverse the queue and free each node
    queue_node_t *temp = current;
    current = current->next;
    free(temp);
  }
  // Reset the queue's head and tail to NULL
  q->head = NULL;
  q->tail = NULL;

  // Unlock the mutex since finished removinf all nodes from queue. Also, need
  // to release the mutex before destroying the mutex itself.
  if (pthread_mutex_unlock(&q->mutex) != 0) {
    fprintf(stderr, "Mutex unlock failed in destroy_queue\n");
    exit(EXIT_FAILURE);
  }

  // Destroy the mutex
  if (pthread_mutex_destroy(&q->mutex) != 0) {
    fprintf(stderr, "Mutex destroy failed in destroy_queue\n");
    exit(EXIT_FAILURE);
  }

  // Destroy the semaphore
  if (sem_destroy(&q->sem) != 0) {
    fprintf(stderr, "Semaphore destroy failed in destroy_queue\n");
    exit(EXIT_FAILURE);
  }

  // Free the memory allocated for the queue structure itself
  free(q);
}
