/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

/*
 * KDE-style desktop models for ReUnix UDE: Kickoff-style launcher categories,
 * KRunner-style global search, and the panel task manager.
 *
 * This is ReUnix C11 code styled after KDE Plasma workflows. It is not KDE
 * software and contains no Qt, KDE or X11 code.
 */

#ifndef UDE_KDE_H
#define UDE_KDE_H

#include <stdbool.h>

#include "ude/ude_actions.h"
#include "ude/ude_platform.h"
#include "ude/ude_search.h"
#include "ude/ude_wm.h"

#define UDE_KDE_LAUNCHER_MAX_ITEMS 24
#define UDE_KDE_KRUNNER_MAX_RESULTS 12
#define UDE_KDE_TASK_MAX UDE_MAX_WINDOWS

typedef struct ude_kde_category {
    const char *id;
    const char *label;
    const char *catalog_category;
} ude_kde_category;

typedef struct ude_kde_launcher_entry {
    const char *name;
    const char *category;
    const char *glyph;
    ude_desktop_action action;
    bool favourite;
    const char *origin;
} ude_kde_launcher_entry;

int ude_kde_category_count(void);
const ude_kde_category *ude_kde_category_at(int index);
int ude_kde_launcher_build(int category_index, const char *query,
                           ude_kde_launcher_entry *out, int capacity);
const char *ude_kde_catalog_category(const char *catalog_category);
int ude_kde_launcher_category_for(const char *catalog_category);

#define UDE_KDE_LEAVE_COUNT 3
const char *ude_kde_leave_label(int index);
ude_desktop_action ude_kde_leave_action(int index);

typedef enum ude_krunner_kind {
    UDE_KRUNNER_APP = 0,
    UDE_KRUNNER_ACTION,
    UDE_KRUNNER_FILE
} ude_krunner_kind;

typedef struct ude_krunner_result {
    ude_krunner_kind kind;
    char title[64];
    char subtitle[64];
    ude_desktop_action action;
    char path[UDE_PATH_CAPACITY];
} ude_krunner_result;

typedef struct ude_krunner_state {
    char query[64];
    ude_krunner_result results[UDE_KDE_KRUNNER_MAX_RESULTS];
    int count;
    int selected;
} ude_krunner_state;

void ude_krunner_init(ude_krunner_state *state);
int ude_krunner_query(ude_krunner_state *state, const char *query,
                      const ude_search_state *files);
bool ude_krunner_move_selection(ude_krunner_state *state, int delta);
const ude_krunner_result *ude_krunner_selected(const ude_krunner_state *state);
const char *ude_krunner_kind_label(ude_krunner_kind kind);

typedef struct ude_kde_task_entry {
    int window_id;
    ude_window_kind kind;
    char title[UDE_WINDOW_TITLE_CAPACITY];
    bool active;
    bool minimized;
} ude_kde_task_entry;

int ude_kde_task_list(ude_window_manager *manager, ude_kde_task_entry *out, int capacity);
bool ude_kde_task_activate(ude_window_manager *manager, int window_id);
bool ude_kde_task_minimize(ude_window_manager *manager, int window_id);
bool ude_kde_task_close(ude_window_manager *manager, int window_id);

#endif
