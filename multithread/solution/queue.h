/* queue.h */
#ifndef QUEUE_H
#define QUEUE_H

#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>

// A node in our doubly-linked queue
typedef struct queue_node {
    void *item;
    struct queue_node *next;
    struct queue_node *prev;
} queue_node_t;

// Queue structure with a mutex for thread safety and a semaphore for item tracking
struct queue {
    pthread_mutex_t lock;
    sem_t availableItems;
    queue_node_t *head;
    queue_node_t *tail;
};

// Function prototypes
struct queue* make_queue();
void enqueue(struct queue *q, void *item);
void* dequeue(struct queue *q);
void destroy_queue(struct queue *q);

#endif // QUEUE_H
