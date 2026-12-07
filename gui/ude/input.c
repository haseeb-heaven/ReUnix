/* ReUnix project code; not part of original Research Unix V7. */

#include "ude/ude_input.h"

#include <string.h>

void ude_input_init(ude_input_queue *queue)
{
    if (queue == NULL)
        return;

    memset(queue, 0, sizeof(*queue));
}

bool ude_input_push(ude_input_queue *queue, ude_event event)
{
    if (queue == NULL || queue->count >= UDE_EVENT_QUEUE_CAPACITY)
        return false;

    queue->events[queue->tail] = event;
    queue->tail = (queue->tail + 1) % UDE_EVENT_QUEUE_CAPACITY;
    queue->count++;
    return true;
}

bool ude_input_pop(ude_input_queue *queue, ude_event *event)
{
    if (queue == NULL || event == NULL || queue->count == 0)
        return false;

    *event = queue->events[queue->head];
    queue->head = (queue->head + 1) % UDE_EVENT_QUEUE_CAPACITY;
    queue->count--;
    return true;
}

bool ude_input_peek(const ude_input_queue *queue, ude_event *event)
{
    if (queue == NULL || event == NULL || queue->count == 0)
        return false;

    *event = queue->events[queue->head];
    return true;
}

int ude_input_count(const ude_input_queue *queue)
{
    return queue != NULL ? queue->count : 0;
}

void ude_input_clear(ude_input_queue *queue)
{
    if (queue == NULL)
        return;

    queue->head = 0;
    queue->tail = 0;
    queue->count = 0;
}
