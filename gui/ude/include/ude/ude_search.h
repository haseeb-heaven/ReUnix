/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_SEARCH_H
#define UDE_SEARCH_H

#include <stdbool.h>

#include "ude/ude_platform.h"

#define UDE_SEARCH_MAX_RESULTS 64
#define UDE_RECENT_MAX 24

typedef struct ude_search_result {
    char path[UDE_PATH_CAPACITY];
    bool is_directory;
} ude_search_result;

typedef struct ude_search_state {
    ude_search_result results[UDE_SEARCH_MAX_RESULTS];
    int count;
    int scanned;
} ude_search_state;

typedef struct ude_recent_files {
    char paths[UDE_RECENT_MAX][UDE_PATH_CAPACITY];
    int count;
    char storage_path[UDE_PATH_CAPACITY];
} ude_recent_files;

void ude_search_init(ude_search_state *state);
int ude_search_run(ude_search_state *state, const char *root, const char *query, int max_depth,
                   int max_results);

void ude_recent_init(ude_recent_files *recent, const char *storage_path);
bool ude_recent_add(ude_recent_files *recent, const char *path);
bool ude_recent_load(ude_recent_files *recent);
bool ude_recent_save(ude_recent_files *recent);
const char *ude_recent_get(const ude_recent_files *recent, int index);
int ude_recent_count(const ude_recent_files *recent);
void ude_recent_clear(ude_recent_files *recent);

#endif
