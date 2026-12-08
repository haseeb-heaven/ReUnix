/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_INPUT_H
#define UDE_INPUT_H

#include <stdbool.h>
#include <stddef.h>

#include "ude/ude_event.h"

#define UDE_EVENT_QUEUE_CAPACITY 128

typedef struct ude_input_queue {
    ude_event events[UDE_EVENT_QUEUE_CAPACITY];
    int head;
    int tail;
    int count;
} ude_input_queue;

void ude_input_init(ude_input_queue *queue);
bool ude_input_push(ude_input_queue *queue, ude_event event);
bool ude_input_pop(ude_input_queue *queue, ude_event *event);
bool ude_input_peek(const ude_input_queue *queue, ude_event *event);
int ude_input_count(const ude_input_queue *queue);
void ude_input_clear(ude_input_queue *queue);

#endif
