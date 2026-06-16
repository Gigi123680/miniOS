/* queue.c */
#include "queue.h"

// Create and initialize a new queue
struct queue* make_queue() {
    struct queue* q = (struct queue*)malloc(sizeof(struct queue));
    if (!q) {
        fprintf(stderr, "Error allocating queue\n");
        return NULL;
    }
    if (pthread_mutex_init(&q->lock, NULL) != 0) {
        fprintf(stderr, "Error initializing mutex\n");
        free(q);
        return NULL;
    }
    if (sem_init(&q->availableItems, 0, 0) != 0) {
        fprintf(stderr, "Error initializing semaphore\n");
        pthread_mutex_destroy(&q->lock);
        free(q);
        return NULL;
    }
    q->head = NULL;
    q->tail = NULL;
    return q;
}

// Enqueue a new item
void enqueue(struct queue *q, void *item) {
    if (!q) return;
    queue_node_t* newNode = (queue_node_t*)malloc(sizeof(queue_node_t));
    if (!newNode) {
        fprintf(stderr, "Error allocating new queue node\n");
        return;
    }
    newNode->item = item;
    newNode->next = NULL;
    newNode->prev = NULL;

    pthread_mutex_lock(&q->lock);

    if (q->tail == NULL) {
        q->head = newNode;
        q->tail = newNode;
    } else {
        q->tail->next = newNode;
        newNode->prev = q->tail;
        q->tail = newNode;
    }

    pthread_mutex_unlock(&q->lock);
    sem_post(&q->availableItems);
}

// Dequeue an item (non-blocking: returns NULL immediately if no item is available)
void* dequeue(struct queue *q) {
    if (!q) return NULL;
    // Very important to wait first!
    sem_wait(&q->availableItems);
    pthread_mutex_lock(&q->lock);

    queue_node_t* oldHead = q->head;
    void* item = NULL;
    if (oldHead) {
        item = oldHead->item;
        q->head = oldHead->next;
        if (q->head == NULL) {
            q->tail = NULL;
        } else {
            q->head->prev = NULL;
        }
        free(oldHead);
    }

    pthread_mutex_unlock(&q->lock);
    return item;
}

// Destroy the queue
void destroy_queue(struct queue *q) {
    if (!q) return;
    pthread_mutex_lock(&q->lock);

    queue_node_t* current = q->head;
    while (current) {
        queue_node_t* temp = current;
        current = current->next;
        free(temp);
    }
    q->head = NULL;
    q->tail = NULL;
    pthread_mutex_unlock(&q->lock);

    pthread_mutex_destroy(&q->lock);
    sem_destroy(&q->availableItems);
    free(q);
}
