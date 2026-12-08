/* ReUnix project code; not part of original Research Unix V7. */

#include "ude/ude_input.h"
#include "ude/ude_platform.h"

#include <stdio.h>
#include <string.h>

static char ude_clipboard_buffer[4096];
static char ude_trash_directory[UDE_PATH_CAPACITY] = "/tmp/trash_root";

void ude_clipboard_set(const char *text)
{
    if (text == NULL) {
        ude_clipboard_buffer[0] = '\0';
        return;
    }
    snprintf(ude_clipboard_buffer, sizeof(ude_clipboard_buffer), "%s", text);
}

const char *ude_clipboard_get(void)
{
    return ude_clipboard_buffer;
}

void ude_trash_set_directory(const char *path)
{
    if (path == NULL || path[0] == '\0') {
        snprintf(ude_trash_directory, sizeof(ude_trash_directory), "/tmp/trash_root");
        return;
    }
    snprintf(ude_trash_directory, sizeof(ude_trash_directory), "%s", path);
}

const char *ude_trash_get_directory(void)
{
    return ude_trash_directory;
}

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
