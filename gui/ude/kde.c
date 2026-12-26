/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/ude_kde.h"

#include "ude/ude_menu.h"

#include <stdio.h>
#include <string.h>

#include "ude/ude_catalog.h"

static const ude_kde_category kde_categories[] = {
    {"favourites", "Favorites", NULL},
    {"applications", "Applications", NULL},
    {"system", "System", "System"},
    {"utilities", "Utilities", "Utilities"},
    {"graphics", "Graphics", "Graphics"},
    {"office", "Office", "Office"},
    {"games", "Games", "Games"},
};

int ude_kde_category_count(void)
{
    return (int)(sizeof(kde_categories) / sizeof(kde_categories[0]));
}

const ude_kde_category *ude_kde_category_at(int index)
{
    if (index < 0 || index >= ude_kde_category_count())
        return NULL;
    return &kde_categories[index];
}

const char *ude_kde_catalog_category(const char *catalog_category)
{
    if (catalog_category == NULL)
        return "Utilities";
    if (strcmp(catalog_category, "AT&T Unix") == 0)
        return "Utilities";
    return catalog_category;
}

int ude_kde_launcher_category_for(const char *catalog_category)
{
    const char *normalized = ude_kde_catalog_category(catalog_category);

    for (int index = 2; index < ude_kde_category_count(); index++) {
        if (strcmp(kde_categories[index].catalog_category, normalized) == 0)
            return index;
    }
    return -1;
}

static bool kde_contains_ci(const char *text, const char *needle)
{
    size_t needle_length;

    if (needle == NULL || needle[0] == '\0')
        return true;
    if (text == NULL)
        return false;
    needle_length = strlen(needle);
    for (size_t start = 0; text[start] != '\0'; start++) {
        size_t offset = 0;
        while (offset < needle_length && text[start + offset] != '\0') {
            char left = text[start + offset];
            char right = needle[offset];
            if (left >= 'A' && left <= 'Z')
                left = (char)(left - 'A' + 'a');
            if (right >= 'A' && right <= 'Z')
                right = (char)(right - 'A' + 'a');
            if (left != right)
                break;
            offset++;
        }
        if (offset == needle_length)
            return true;
    }
    return false;
}

int ude_kde_launcher_build(int category_index, const char *query,
                           ude_kde_launcher_entry *out, int capacity)
{
    const ude_app_catalog_entry *entries = ude_catalog_entries();
    int catalog_count = ude_catalog_count();
    int result_count = 0;

    if (out == NULL || capacity <= 0)
        return 0;
    if (category_index < 0 || category_index >= ude_kde_category_count())
        category_index = 0;
    if (entries == NULL)
        return 0;

    for (int index = 0; index < catalog_count && result_count < capacity; index++) {
        const ude_app_catalog_entry *entry = &entries[index];
        const char *normalized = ude_kde_catalog_category(entry->category);
        if (!ude_menu_is_enabled(entry->identifier))
            continue;
        bool searching = query != NULL && query[0] != '\0';
        bool include = false;

        /* Like Kickoff, typing searches the whole catalog instead of the tab. */
        if (searching)
            include = true;
        else if (category_index == 0)
            include = entry->pinned;
        else if (category_index == 1)
            include = true;
        else
            include = strcmp(normalized, kde_categories[category_index].catalog_category) == 0;
        if (!include)
            continue;
        if (!kde_contains_ci(entry->name, query) &&
            !kde_contains_ci(entry->short_name, query) &&
            !kde_contains_ci(entry->category, query) &&
            !kde_contains_ci(entry->glyph, query))
            continue;

        out[result_count].name = entry->name;
        out[result_count].category = normalized;
        out[result_count].glyph = entry->glyph;
        out[result_count].action = entry->action;
        out[result_count].favourite = entry->pinned;
        out[result_count].origin = entry->origin != NULL ? entry->origin : "MODERN";
        result_count++;
    }
    return result_count;
}

const char *ude_kde_leave_label(int index)
{
    switch (index) {
    case 0:
        return "Lock";
    case 1:
        return "Log Out";
    case 2:
        return "Shut Down";
    default:
        return "Lock";
    }
}

ude_desktop_action ude_kde_leave_action(int index)
{
    switch (index) {
    case 0:
        return UDE_DESKTOP_ACTION_LOCK_SESSION;
    case 1:
        return UDE_DESKTOP_ACTION_SIGN_OUT;
    case 2:
        return UDE_DESKTOP_ACTION_EXIT;
    default:
        return UDE_DESKTOP_ACTION_LOCK_SESSION;
    }
}

typedef struct kde_action_entry {
    const char *name;
    const char *subtitle;
    ude_desktop_action action;
} kde_action_entry;

static const kde_action_entry kde_actions[] = {
    {"System Settings", "Configure the desktop", UDE_DESKTOP_ACTION_OPEN_SETTINGS},
    {"System Monitor", "View processes and resources", UDE_DESKTOP_ACTION_OPEN_SYSMON},
    {"Show Desktop", "Minimise all windows", UDE_DESKTOP_ACTION_SHOW_DESKTOP},
    {"Lock Session", "Lock the screen", UDE_DESKTOP_ACTION_LOCK_SESSION},
    {"Switch Window", "Focus the next open window", UDE_DESKTOP_ACTION_SWITCHER_NEXT},
    {"Overview", "Show all open windows", UDE_DESKTOP_ACTION_OPEN_OVERVIEW},
    {"Log Out", "Close all apps and end the desktop session", UDE_DESKTOP_ACTION_SIGN_OUT},
};

static int kde_match_rank(const char *text, const char *query)
{
    size_t query_length;
    size_t text_length;

    if (query == NULL || query[0] == '\0')
        return -1;
    if (text == NULL)
        return -1;
    if (!kde_contains_ci(text, query))
        return -1;
    query_length = strlen(query);
    text_length = strlen(text);
    if (text_length == query_length) {
        size_t index = 0;
        while (index < query_length) {
            char left = text[index];
            char right = query[index];
            if (left >= 'A' && left <= 'Z')
                left = (char)(left - 'A' + 'a');
            if (right >= 'A' && right <= 'Z')
                right = (char)(right - 'A' + 'a');
            if (left != right)
                break;
            index++;
        }
        if (index == query_length)
            return 0;
    }
    if (text_length > query_length) {
        size_t index = 0;
        while (index < query_length) {
            char left = text[index];
            char right = query[index];
            if (left >= 'A' && left <= 'Z')
                left = (char)(left - 'A' + 'a');
            if (right >= 'A' && right <= 'Z')
                right = (char)(right - 'A' + 'a');
            if (left != right)
                break;
            index++;
        }
        if (index == query_length)
            return 1;
    }
    return 2;
}

typedef struct kde_candidate {
    int rank;
    int kind;
    int order;
    ude_krunner_result result;
} kde_candidate;

#define UDE_KDE_KRUNNER_CANDIDATES 24

static const char *kde_basename(const char *path)
{
    const char *slash = NULL;

    if (path == NULL)
        return "";
    for (const char *cursor = path; *cursor != '\0'; cursor++) {
        if (*cursor == '/')
            slash = cursor;
    }
    return slash != NULL ? slash + 1 : path;
}

static void kde_candidate_insert(kde_candidate *candidates, int *count, int capacity,
                                 const kde_candidate *candidate)
{
    int position = *count;

    if (*count >= capacity)
        position = capacity - 1;
    while (position > 0) {
        const kde_candidate *previous = &candidates[position - 1];
        bool before = candidate->rank < previous->rank ||
                      (candidate->rank == previous->rank &&
                       candidate->kind < previous->kind);
        if (!before)
            break;
        if (position < capacity)
            candidates[position] = candidates[position - 1];
        position--;
    }
    if (position < capacity) {
        candidates[position] = *candidate;
        if (*count < capacity)
            (*count)++;
    }
}

int ude_krunner_query(ude_krunner_state *state, const char *query,
                      const ude_search_state *files)
{
    kde_candidate candidates[UDE_KDE_KRUNNER_CANDIDATES];
    int candidate_count = 0;
    const ude_app_catalog_entry *entries = ude_catalog_entries();
    int catalog_count = ude_catalog_count();
    int order = 0;

    if (state == NULL)
        return 0;
    memset(state->results, 0, sizeof(state->results));
    state->count = 0;
    state->selected = 0;
    snprintf(state->query, sizeof(state->query), "%s", query != NULL ? query : "");
    if (query == NULL || query[0] == '\0')
        return 0;

    if (entries != NULL) {
        for (int index = 0; index < catalog_count; index++) {
            int rank = kde_match_rank(entries[index].name, query);
            if (rank < 0)
                rank = kde_match_rank(entries[index].short_name, query);
            if (rank < 0)
                rank = kde_match_rank(entries[index].category, query);
            if (rank < 0)
                continue;
            {
                kde_candidate candidate;
                memset(&candidate, 0, sizeof(candidate));
                candidate.rank = rank;
                candidate.kind = UDE_KRUNNER_APP;
                candidate.order = order++;
                candidate.result.kind = UDE_KRUNNER_APP;
                snprintf(candidate.result.title, sizeof(candidate.result.title), "%s",
                         entries[index].name);
                snprintf(candidate.result.subtitle, sizeof(candidate.result.subtitle),
                         "Application - %s", entries[index].category);
                candidate.result.action = entries[index].action;
                kde_candidate_insert(candidates, &candidate_count, UDE_KDE_KRUNNER_CANDIDATES,
                                     &candidate);
            }
        }
    }

    for (size_t index = 0; index < sizeof(kde_actions) / sizeof(kde_actions[0]); index++) {
        int rank = kde_match_rank(kde_actions[index].name, query);
        if (rank < 0)
            continue;
        {
            kde_candidate candidate;
            memset(&candidate, 0, sizeof(candidate));
            candidate.rank = rank;
            candidate.kind = UDE_KRUNNER_ACTION;
            candidate.order = order++;
            candidate.result.kind = UDE_KRUNNER_ACTION;
            snprintf(candidate.result.title, sizeof(candidate.result.title), "%s",
                     kde_actions[index].name);
            snprintf(candidate.result.subtitle, sizeof(candidate.result.subtitle), "%s",
                     kde_actions[index].subtitle);
            candidate.result.action = kde_actions[index].action;
            kde_candidate_insert(candidates, &candidate_count, UDE_KDE_KRUNNER_CANDIDATES,
                                 &candidate);
        }
    }

    if (files != NULL) {
        for (int index = 0; index < files->count; index++) {
            const char *path = files->results[index].path;
            int rank = kde_match_rank(kde_basename(path), query);
            if (rank < 0)
                rank = kde_match_rank(path, query);
            if (rank < 0)
                continue;
            {
                kde_candidate candidate;
                memset(&candidate, 0, sizeof(candidate));
                candidate.rank = rank;
                candidate.kind = UDE_KRUNNER_FILE;
                candidate.order = order++;
                candidate.result.kind = UDE_KRUNNER_FILE;
                snprintf(candidate.result.title, sizeof(candidate.result.title), "%.60s",
                         kde_basename(path));
                snprintf(candidate.result.subtitle, sizeof(candidate.result.subtitle), "File");
                candidate.result.action = UDE_DESKTOP_ACTION_NONE;
                snprintf(candidate.result.path, sizeof(candidate.result.path), "%s", path);
                kde_candidate_insert(candidates, &candidate_count, UDE_KDE_KRUNNER_CANDIDATES,
                                     &candidate);
            }
        }
    }

    state->count = candidate_count < UDE_KDE_KRUNNER_MAX_RESULTS
                       ? candidate_count
                       : UDE_KDE_KRUNNER_MAX_RESULTS;
    for (int index = 0; index < state->count; index++)
        state->results[index] = candidates[index].result;
    return state->count;
}

void ude_krunner_init(ude_krunner_state *state)
{
    if (state == NULL)
        return;
    memset(state, 0, sizeof(*state));
    state->selected = 0;
}

bool ude_krunner_move_selection(ude_krunner_state *state, int delta)
{
    int next;

    if (state == NULL || state->count <= 0 || delta == 0)
        return false;
    next = (state->selected + delta) % state->count;
    if (next < 0)
        next += state->count;
    state->selected = next;
    return true;
}

const ude_krunner_result *ude_krunner_selected(const ude_krunner_state *state)
{
    if (state == NULL || state->count <= 0 || state->selected < 0 ||
        state->selected >= state->count)
        return NULL;
    return &state->results[state->selected];
}

const char *ude_krunner_kind_label(ude_krunner_kind kind)
{
    switch (kind) {
    case UDE_KRUNNER_APP:
        return "App";
    case UDE_KRUNNER_ACTION:
        return "Action";
    case UDE_KRUNNER_FILE:
        return "File";
    default:
        return "Item";
    }
}

int ude_kde_task_list(ude_window_manager *manager, ude_kde_task_entry *out, int capacity)
{
    ude_window *active;
    int count = 0;

    if (manager == NULL || out == NULL || capacity <= 0)
        return 0;
    active = ude_wm_active_window(manager);
    for (int index = 0; index < UDE_MAX_WINDOWS && count < capacity; index++) {
        ude_window *window = &manager->windows[index];
        if (!window->in_use)
            continue;
        out[count].window_id = window->identifier;
        out[count].kind = window->kind;
        snprintf(out[count].title, sizeof(out[count].title), "%s", window->title);
        out[count].active = (window == active);
        out[count].minimized = window->state == UDE_WINDOW_STATE_MINIMIZED;
        count++;
    }
    return count;
}

static ude_window *kde_task_find(ude_window_manager *manager, int window_id)
{
    if (manager == NULL || window_id <= 0)
        return NULL;
    for (int index = 0; index < UDE_MAX_WINDOWS; index++) {
        ude_window *window = &manager->windows[index];
        if (window->in_use && window->identifier == window_id)
            return window;
    }
    return NULL;
}

bool ude_kde_task_activate(ude_window_manager *manager, int window_id)
{
    ude_window *window = kde_task_find(manager, window_id);

    if (window == NULL)
        return false;
    if (window->state == UDE_WINDOW_STATE_MINIMIZED)
        ude_wm_restore_window(manager, window);
    ude_wm_focus_window(manager, window);
    return true;
}

bool ude_kde_task_minimize(ude_window_manager *manager, int window_id)
{
    ude_window *window = kde_task_find(manager, window_id);

    if (window == NULL)
        return false;
    return ude_wm_minimize_window(manager, window);
}

bool ude_kde_task_close(ude_window_manager *manager, int window_id)
{
    ude_window *window = kde_task_find(manager, window_id);

    if (window == NULL)
        return false;
    return ude_wm_close_window(manager, window);
}
