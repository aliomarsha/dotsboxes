#ifndef MSGQUEUE_H
#define MSGQUEUE_H

#include <pthread.h>
#include "board.h"

typedef enum { MSG_MOVE, MSG_QUIT } MsgType;

typedef struct msgNode {
    MsgType type;
    Move move;
    struct msgNode *next;
} MsgNode;

/* A queue (Lecture 6) shared by two threads, protected by a mutex. */
typedef struct {
    MsgNode *head;
    MsgNode *tail;
    pthread_mutex_t lock;
} MsgQueue;

void mq_init(MsgQueue *q);
int  mq_push(MsgQueue *q, MsgType type, const Move *m);   /* enqueue at the tail; 0 on success */
int  mq_pop(MsgQueue *q, MsgType *type, Move *m);         /* dequeue from the head; 1 if a message was taken */
void mq_destroy(MsgQueue *q);                             /* frees what is left in the queue */

#endif
