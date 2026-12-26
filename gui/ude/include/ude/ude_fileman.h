/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_FILEMAN_H
#define UDE_FILEMAN_H

#include <stdbool.h>

#include "ude/ude_platform.h"

#define UDE_FILE_MANAGER_STATUS_CAPACITY 192

typedef enum ude_file_manager_prompt_action {
    UDE_FILE_MANAGER_PROMPT_NONE = 0,
    UDE_FILE_MANAGER_PROMPT_NEW_FILE,
    UDE_FILE_MANAGER_PROMPT_NEW_DIRECTORY,
    UDE_FILE_MANAGER_PROMPT_COPY,
    UDE_FILE_MANAGER_PROMPT_RENAME,
    UDE_FILE_MANAGER_PROMPT_DELETE,
    UDE_FILE_MANAGER_PROMPT_SEARCH,
    UDE_FILE_MANAGER_PROMPT_CHMOD
} ude_file_manager_prompt_action;

typedef struct ude_file_manager {
    char current_path[UDE_PATH_CAPACITY];
    char filter[UDE_PATH_CAPACITY];
    ude_directory_entry entries[UDE_DIRECTORY_ENTRY_CAPACITY];
    int entry_count;
    int selected_index;
    int scroll_offset;
    char status[UDE_FILE_MANAGER_STATUS_CAPACITY];
    bool prompt_active;
    ude_file_manager_prompt_action prompt_action;
    char prompt_text[UDE_PATH_CAPACITY];
} ude_file_manager;

bool ude_fileman_initialize(ude_file_manager *manager, const char *start_path);
bool ude_fileman_refresh(ude_file_manager *manager);
bool ude_fileman_navigate(ude_file_manager *manager, const char *path);
bool ude_fileman_go_up(ude_file_manager *manager);
bool ude_fileman_go_home(ude_file_manager *manager);
bool ude_fileman_set_selection(ude_file_manager *manager, int index);
bool ude_fileman_activate_selection(ude_file_manager *manager);
const ude_directory_entry *ude_fileman_selected_entry(ude_file_manager *manager);
bool ude_fileman_create_file(ude_file_manager *manager, const char *name);
bool ude_fileman_create_directory(ude_file_manager *manager, const char *name);
bool ude_fileman_copy_selected(ude_file_manager *manager, const char *new_name);
bool ude_fileman_copy_to_clipboard(ude_file_manager *manager);
bool ude_fileman_paste_from_clipboard(ude_file_manager *manager);
bool ude_fileman_rename_selected(ude_file_manager *manager, const char *new_name);
bool ude_fileman_delete_selected(ude_file_manager *manager);
bool ude_fileman_chmod_selected(ude_file_manager *manager, int mode);
bool ude_fileman_set_filter(ude_file_manager *manager, const char *filter);
bool ude_fileman_compress_selected(ude_file_manager *manager);
bool ude_fileman_extract_selected(ude_file_manager *manager);
void ude_fileman_set_status(ude_file_manager *manager, const char *text);

bool ude_fileman_begin_prompt(ude_file_manager *manager,
                              ude_file_manager_prompt_action action);
void ude_fileman_cancel_prompt(ude_file_manager *manager);
bool ude_fileman_apply_prompt(ude_file_manager *manager);
void ude_fileman_prompt_append(ude_file_manager *manager, char character);
void ude_fileman_prompt_backspace(ude_file_manager *manager);

#endif
