/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/ude_notification.h"

#include <stdio.h>
#include <string.h>

#define UDE_NOTIFICATION_POPUP_MS 4500U

void ude_notifications_init(ude_notification_center *center)
{
    if (center == NULL)
        return;
    memset(center, 0, sizeof(*center));
    center->next_identifier = 1;
    center->popup_identifier = -1;
}

static void update_unread(ude_notification_center *center)
{
    center->unread_count = 0;
    for (int index = 0; index < center->count; index++) {
        if (!center->items[index].read)
            center->unread_count++;
    }
}

int ude_notifications_push(ude_notification_center *center, const char *title,
                           const char *body, const char *source, int urgency,
                           uint64_t now_ms)
{
    ude_notification *notification;

    if (center == NULL)
        return -1;
    if (center->count >= UDE_NOTIFICATION_MAX) {
        memmove(&center->items[0], &center->items[1],
                sizeof(center->items[0]) * (UDE_NOTIFICATION_MAX - 1));
        center->count = UDE_NOTIFICATION_MAX - 1;
    }

    notification = &center->items[center->count++];
    memset(notification, 0, sizeof(*notification));
    notification->identifier = center->next_identifier++;
    snprintf(notification->title, sizeof(notification->title), "%s",
             title != NULL ? title : "Notification");
    snprintf(notification->body, sizeof(notification->body), "%s", body != NULL ? body : "");
    snprintf(notification->source, sizeof(notification->source), "%s",
             source != NULL ? source : "UDE");
    notification->timestamp_ms = now_ms;
    notification->urgency = urgency;
    notification->read = false;

    if (!center->do_not_disturb) {
        center->popup_identifier = notification->identifier;
        center->popup_until_ms = now_ms + UDE_NOTIFICATION_POPUP_MS;
    }
    update_unread(center);
    center->dirty = true;
    return notification->identifier;
}

bool ude_notifications_dismiss(ude_notification_center *center, int identifier)
{
    if (center == NULL)
        return false;

    for (int index = 0; index < center->count; index++) {
        if (center->items[index].identifier != identifier)
            continue;
        for (int move = index; move + 1 < center->count; move++)
            center->items[move] = center->items[move + 1];
        center->count--;
        if (center->popup_identifier == identifier)
            center->popup_identifier = -1;
        update_unread(center);
        center->dirty = true;
        return true;
    }
    return false;
}

void ude_notifications_mark_all_read(ude_notification_center *center)
{
    if (center == NULL)
        return;
    for (int index = 0; index < center->count; index++)
        center->items[index].read = true;
    center->unread_count = 0;
    center->dirty = true;
}

void ude_notifications_clear(ude_notification_center *center)
{
    if (center == NULL)
        return;
    center->count = 0;
    center->unread_count = 0;
    center->popup_identifier = -1;
    center->dirty = true;
}

int ude_notifications_unread(const ude_notification_center *center)
{
    return center != NULL ? center->unread_count : 0;
}

bool ude_notifications_popup(const ude_notification_center *center, uint64_t now_ms,
                             ude_notification *out_notification)
{
    if (center == NULL || out_notification == NULL || center->popup_identifier < 0 ||
        now_ms >= center->popup_until_ms)
        return false;

    for (int index = 0; index < center->count; index++) {
        if (center->items[index].identifier == center->popup_identifier) {
            *out_notification = center->items[index];
            return true;
        }
    }
    return false;
}

void ude_notifications_tick(ude_notification_center *center, uint64_t now_ms)
{
    if (center == NULL)
        return;
    if (center->popup_identifier >= 0 && now_ms >= center->popup_until_ms) {
        center->popup_identifier = -1;
        center->dirty = true;
    }
}
