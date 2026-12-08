/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_NOTIFICATION_H
#define UDE_NOTIFICATION_H

#include <stdbool.h>
#include <stdint.h>

#define UDE_NOTIFICATION_MAX 24
#define UDE_NOTIFICATION_TITLE_CAPACITY 48
#define UDE_NOTIFICATION_BODY_CAPACITY 128
#define UDE_NOTIFICATION_SOURCE_CAPACITY 32

typedef struct ude_notification {
    int identifier;
    char title[UDE_NOTIFICATION_TITLE_CAPACITY];
    char body[UDE_NOTIFICATION_BODY_CAPACITY];
    char source[UDE_NOTIFICATION_SOURCE_CAPACITY];
    uint64_t timestamp_ms;
    int urgency;
    bool read;
} ude_notification;

typedef struct ude_notification_center {
    ude_notification items[UDE_NOTIFICATION_MAX];
    int count;
    int next_identifier;
    int unread_count;
    int popup_identifier;
    uint64_t popup_until_ms;
    bool do_not_disturb;
    bool dirty;
} ude_notification_center;

void ude_notifications_init(ude_notification_center *center);
int ude_notifications_push(ude_notification_center *center, const char *title,
                           const char *body, const char *source, int urgency,
                           uint64_t now_ms);
bool ude_notifications_dismiss(ude_notification_center *center, int identifier);
void ude_notifications_mark_all_read(ude_notification_center *center);
void ude_notifications_clear(ude_notification_center *center);
int ude_notifications_unread(const ude_notification_center *center);
bool ude_notifications_popup(const ude_notification_center *center, uint64_t now_ms,
                             ude_notification *out_notification);
void ude_notifications_tick(ude_notification_center *center, uint64_t now_ms);

#endif
