#include <stdlib.h>
#include "msgqueue.h"

void mq_init(MsgQueue *q)
{
    q->head = NULL;
    q->tail = NULL;
    pthread_mutex_init(&q->lock, NULL);
}

int mq_push(MsgQueue *q, MsgType type, const Move *m)
{
    MsgNode *node = (MsgNode *)malloc(sizeof(MsgNode));
    if (node == NULL)
        return -1;

    node->type = type;
    if (m != NULL)
        node->move = *m;
    else
        node->move.r1 = node->move.c1 = node->move.r2 = node->move.c2 = 0;
    node->next = NULL;

    pthread_mutex_lock(&q->lock);               /* only one thread may change the queue at a time */
    if (q->head == NULL)
        q->head = node;
    else
        q->tail->next = node;
    q->tail = node;
    pthread_mutex_unlock(&q->lock);
    return 0;
}

int mq_pop(MsgQueue *q, MsgType *type, Move *m)
{
    MsgNode *temp;

    pthread_mutex_lock(&q->lock);
    if (q->head == NULL) {
        pthread_mutex_unlock(&q->lock);
        return 0;
    }
    temp = q->head;
    q->head = q->head->next;
    if (q->head == NULL)
        q->tail = NULL;
    pthread_mutex_unlock(&q->lock);

    *type = temp->type;
    *m = temp->move;
    free(temp);
    return 1;
}

void mq_destroy(MsgQueue *q)
{
    MsgType type;
    Move m;
    while (mq_pop(q, &type, &m))
        ;
    pthread_mutex_destroy(&q->lock);
}
