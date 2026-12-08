/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/ude_input.h"
#include "ude/ude_clipboard.h"
#include "ude/ude_platform.h"

#include <stdio.h>
#include <string.h>

static char ude_clipboard_buffer[4096];
static char clipboard_history[UDE_CLIPBOARD_HISTORY_MAX][UDE_CLIPBOARD_ENTRY_CAPACITY];
static int clipboard_history_count;
static char ude_trash_directory[UDE_PATH_CAPACITY] = "/tmp/trash_root";

static void clipboard_store_current(const char *text)
{
    if (text == NULL) {
        ude_clipboard_buffer[0] = '\0';
        return;
    }
    snprintf(ude_clipboard_buffer, sizeof(ude_clipboard_buffer), "%s", text);
}

static void clipboard_push_history(const char *text)
{
    if (text == NULL || text[0] == '\0')
        return;
    if (clipboard_history_count > 0 &&
        strcmp(clipboard_history[0], text) == 0)
        return;

    if (clipboard_history_count >= UDE_CLIPBOARD_HISTORY_MAX)
        clipboard_history_count = UDE_CLIPBOARD_HISTORY_MAX - 1;
    for (int index = clipboard_history_count; index > 0; index--)
        memcpy(clipboard_history[index], clipboard_history[index - 1],
               UDE_CLIPBOARD_ENTRY_CAPACITY);
    snprintf(clipboard_history[0], UDE_CLIPBOARD_ENTRY_CAPACITY, "%s", text);
    clipboard_history_count++;
}

void ude_clipboard_set(const char *text)
{
    clipboard_store_current(text);
    clipboard_push_history(text);
}

const char *ude_clipboard_get(void)
{
    return ude_clipboard_buffer;
}

int ude_clipboard_history_count(void)
{
    return clipboard_history_count;
}

const char *ude_clipboard_history_get(int index)
{
    if (index < 0 || index >= clipboard_history_count)
        return NULL;
    return clipboard_history[index];
}

bool ude_clipboard_history_activate(int index)
{
    if (index < 0 || index >= clipboard_history_count)
        return false;
    clipboard_store_current(clipboard_history[index]);
    return true;
}

void ude_clipboard_history_clear(void)
{
    clipboard_history_count = 0;
    clipboard_history[0][0] = '\0';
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
