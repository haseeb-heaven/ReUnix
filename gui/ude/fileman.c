/* ReUnix project code; not part of original Research Unix V7. */

#include "ude/ude_fileman.h"

#include <stdio.h>
#include <string.h>

static void ude_fileman_select_name(ude_file_manager *manager, const char *name)
{
    for (int index = 0; index < manager->entry_count; index++) {
        if (strcmp(manager->entries[index].name, name) == 0) {
            manager->selected_index = index;
            return;
        }
    }
}

bool ude_fileman_initialize(ude_file_manager *manager, const char *start_path)
{
    char home_directory[UDE_PATH_CAPACITY];

    if (manager == NULL)
        return false;

    memset(manager, 0, sizeof(*manager));
    manager->selected_index = 0;

    if (start_path == NULL || start_path[0] == '\0') {
        if (ude_platform_get_home_directory(home_directory, sizeof(home_directory)))
            start_path = home_directory;
        else
            start_path = "/";
    }

    if (!ude_fileman_navigate(manager, start_path)) {
        if (!ude_fileman_navigate(manager, "/"))
            return false;
    }

    ude_fileman_set_status(manager, "Ready");
    return true;
}

bool ude_fileman_refresh(ude_file_manager *manager)
{
    char error[UDE_ERROR_CAPACITY] = {0};
    int entry_count;

    if (manager == NULL || manager->current_path[0] == '\0')
        return false;

    entry_count = ude_platform_list_directory(manager->current_path, manager->entries,
                                              UDE_DIRECTORY_ENTRY_CAPACITY, error,
                                              sizeof(error));
    if (entry_count < 0) {
        manager->entry_count = 0;
        manager->selected_index = 0;
        manager->scroll_offset = 0;
        ude_fileman_set_status(manager, error[0] != '\0' ? error : "Cannot read directory");
        return false;
    }

    manager->entry_count = entry_count;
    if (manager->selected_index >= entry_count)
        manager->selected_index = entry_count > 0 ? entry_count - 1 : 0;
    if (manager->selected_index < 0)
        manager->selected_index = 0;
    if (manager->scroll_offset > manager->selected_index)
        manager->scroll_offset = manager->selected_index;
    return true;
}

bool ude_fileman_navigate(ude_file_manager *manager, const char *path)
{
    char previous_path[UDE_PATH_CAPACITY];

    if (manager == NULL || path == NULL || path[0] == '\0')
        return false;

    snprintf(previous_path, sizeof(previous_path), "%s", manager->current_path);
    if (strlen(path) >= sizeof(manager->current_path)) {
        ude_fileman_set_status(manager, "Path is too long");
        return false;
    }

    snprintf(manager->current_path, sizeof(manager->current_path), "%s", path);
    manager->selected_index = 0;
    manager->scroll_offset = 0;
    manager->prompt_active = false;

    if (!ude_fileman_refresh(manager)) {
        if (previous_path[0] != '\0') {
            snprintf(manager->current_path, sizeof(manager->current_path), "%s", previous_path);
            ude_fileman_refresh(manager);
        }
        return false;
    }

    return true;
}

bool ude_fileman_go_up(ude_file_manager *manager)
{
    char parent_path[UDE_PATH_CAPACITY];

    if (manager == NULL)
        return false;

    if (!ude_platform_parent_path(manager->current_path, parent_path, sizeof(parent_path))) {
        ude_fileman_set_status(manager, "Cannot go to parent directory");
        return false;
    }

    return ude_fileman_navigate(manager, parent_path);
}

bool ude_fileman_go_home(ude_file_manager *manager)
{
    char home_directory[UDE_PATH_CAPACITY];

    if (manager == NULL)
        return false;

    if (!ude_platform_get_home_directory(home_directory, sizeof(home_directory))) {
        ude_fileman_set_status(manager, "Home directory is unavailable");
        return false;
    }

    return ude_fileman_navigate(manager, home_directory);
}

bool ude_fileman_set_selection(ude_file_manager *manager, int index)
{
    if (manager == NULL || index < 0 || index >= manager->entry_count)
        return false;

    manager->selected_index = index;
    return true;
}

const ude_directory_entry *ude_fileman_selected_entry(ude_file_manager *manager)
{
    if (manager == NULL || manager->selected_index < 0 ||
        manager->selected_index >= manager->entry_count)
        return NULL;

    return &manager->entries[manager->selected_index];
}

bool ude_fileman_activate_selection(ude_file_manager *manager)
{
    const ude_directory_entry *entry;
    char target_path[UDE_PATH_CAPACITY];

    entry = ude_fileman_selected_entry(manager);
    if (entry == NULL) {
        ude_fileman_set_status(manager, "No entry selected");
        return false;
    }

    if (!entry->is_directory) {
        ude_fileman_set_status(manager, "Selected entry is not a directory");
        return false;
    }

    if (!ude_platform_join_path(target_path, sizeof(target_path), manager->current_path,
                                entry->name)) {
        ude_fileman_set_status(manager, "Path is too long");
        return false;
    }

    return ude_fileman_navigate(manager, target_path);
}

void ude_fileman_set_status(ude_file_manager *manager, const char *text)
{
    if (manager == NULL)
        return;

    snprintf(manager->status, sizeof(manager->status), "%s", text != NULL ? text : "");
}

bool ude_fileman_create_file(ude_file_manager *manager, const char *name)
{
    char target_path[UDE_PATH_CAPACITY];
    char error[UDE_ERROR_CAPACITY] = {0};

    if (manager == NULL)
        return false;

    if (!ude_platform_is_simple_name(name)) {
        ude_fileman_set_status(manager, "Invalid file name");
        return false;
    }

    if (!ude_platform_join_path(target_path, sizeof(target_path), manager->current_path, name)) {
        ude_fileman_set_status(manager, "Path is too long");
        return false;
    }

    if (!ude_platform_write_file(target_path, "", 0, error, sizeof(error))) {
        ude_fileman_set_status(manager, error[0] != '\0' ? error : "Cannot create file");
        return false;
    }

    ude_fileman_refresh(manager);
    ude_fileman_select_name(manager, name);
    ude_fileman_set_status(manager, "File created");
    return true;
}

bool ude_fileman_create_directory(ude_file_manager *manager, const char *name)
{
    char target_path[UDE_PATH_CAPACITY];
    char error[UDE_ERROR_CAPACITY] = {0};

    if (manager == NULL)
        return false;

    if (!ude_platform_is_simple_name(name)) {
        ude_fileman_set_status(manager, "Invalid directory name");
        return false;
    }

    if (!ude_platform_join_path(target_path, sizeof(target_path), manager->current_path, name)) {
        ude_fileman_set_status(manager, "Path is too long");
        return false;
    }

    if (!ude_platform_create_directory(target_path, error, sizeof(error))) {
        ude_fileman_set_status(manager, error);
        return false;
    }

    ude_fileman_refresh(manager);
    ude_fileman_select_name(manager, name);
    ude_fileman_set_status(manager, "Directory created");
    return true;
}

bool ude_fileman_copy_selected(ude_file_manager *manager, const char *new_name)
{
    const ude_directory_entry *entry;
    char source_path[UDE_PATH_CAPACITY];
    char destination_path[UDE_PATH_CAPACITY];
    char error[UDE_ERROR_CAPACITY] = {0};

    if (manager == NULL)
        return false;

    entry = ude_fileman_selected_entry(manager);
    if (entry == NULL || !entry->is_regular) {
        ude_fileman_set_status(manager, "Select a regular file to copy");
        return false;
    }

    if (!ude_platform_is_simple_name(new_name)) {
        ude_fileman_set_status(manager, "Invalid destination name");
        return false;
    }

    if (!ude_platform_join_path(source_path, sizeof(source_path), manager->current_path,
                                entry->name) ||
        !ude_platform_join_path(destination_path, sizeof(destination_path),
                                manager->current_path, new_name)) {
        ude_fileman_set_status(manager, "Path is too long");
        return false;
    }

    if (!ude_platform_copy_file(source_path, destination_path, error, sizeof(error))) {
        ude_fileman_set_status(manager, error);
        return false;
    }

    ude_fileman_refresh(manager);
    ude_fileman_select_name(manager, new_name);
    ude_fileman_set_status(manager, "File copied");
    return true;
}

bool ude_fileman_rename_selected(ude_file_manager *manager, const char *new_name)
{
    const ude_directory_entry *entry;
    char source_path[UDE_PATH_CAPACITY];
    char destination_path[UDE_PATH_CAPACITY];
    char error[UDE_ERROR_CAPACITY] = {0};

    if (manager == NULL)
        return false;

    entry = ude_fileman_selected_entry(manager);
    if (entry == NULL) {
        ude_fileman_set_status(manager, "No entry selected");
        return false;
    }

    if (!ude_platform_is_simple_name(new_name)) {
        ude_fileman_set_status(manager, "Invalid destination name");
        return false;
    }

    if (strcmp(entry->name, new_name) == 0) {
        ude_fileman_set_status(manager, "Name is unchanged");
        return false;
    }

    if (!ude_platform_join_path(source_path, sizeof(source_path), manager->current_path,
                                entry->name) ||
        !ude_platform_join_path(destination_path, sizeof(destination_path),
                                manager->current_path, new_name)) {
        ude_fileman_set_status(manager, "Path is too long");
        return false;
    }

    if (!ude_platform_rename_path(source_path, destination_path, error, sizeof(error))) {
        ude_fileman_set_status(manager, error);
        return false;
    }

    ude_fileman_refresh(manager);
    ude_fileman_select_name(manager, new_name);
    ude_fileman_set_status(manager, "Entry renamed");
    return true;
}

bool ude_fileman_delete_selected(ude_file_manager *manager)
{
    const ude_directory_entry *entry;
    char target_path[UDE_PATH_CAPACITY];
    char error[UDE_ERROR_CAPACITY] = {0};
    bool removed;

    if (manager == NULL)
        return false;

    entry = ude_fileman_selected_entry(manager);
    if (entry == NULL) {
        ude_fileman_set_status(manager, "No entry selected");
        return false;
    }

    if (!ude_platform_join_path(target_path, sizeof(target_path), manager->current_path,
                                entry->name)) {
        ude_fileman_set_status(manager, "Path is too long");
        return false;
    }

    if (entry->is_directory)
        removed = ude_platform_remove_directory(target_path, error, sizeof(error));
    else
        removed = ude_platform_remove_file(target_path, error, sizeof(error));

    if (!removed) {
        ude_fileman_set_status(manager, error);
        return false;
    }

    ude_fileman_refresh(manager);
    ude_fileman_set_status(manager, "Entry deleted");
    return true;
}

bool ude_fileman_begin_prompt(ude_file_manager *manager,
                              ude_file_manager_prompt_action action)
{
    const ude_directory_entry *entry;

    if (manager == NULL || action == UDE_FILE_MANAGER_PROMPT_NONE)
        return false;

    entry = ude_fileman_selected_entry(manager);
    if (action != UDE_FILE_MANAGER_PROMPT_NEW_DIRECTORY &&
        action != UDE_FILE_MANAGER_PROMPT_NEW_FILE && entry == NULL) {
        ude_fileman_set_status(manager, "No entry selected");
        return false;
    }

    manager->prompt_active = true;
    manager->prompt_action = action;
    manager->prompt_text[0] = '\0';

    switch (action) {
    case UDE_FILE_MANAGER_PROMPT_NEW_FILE:
        snprintf(manager->prompt_text, sizeof(manager->prompt_text), "newfile.txt");
        ude_fileman_set_status(manager, "Enter new file name");
        break;
    case UDE_FILE_MANAGER_PROMPT_COPY:
        snprintf(manager->prompt_text, sizeof(manager->prompt_text), "%s.copy", entry->name);
        break;
    case UDE_FILE_MANAGER_PROMPT_RENAME:
        snprintf(manager->prompt_text, sizeof(manager->prompt_text), "%s", entry->name);
        break;
    case UDE_FILE_MANAGER_PROMPT_DELETE:
        snprintf(manager->status, sizeof(manager->status), "Delete %s? Type y or n",
                 entry->name);
        break;
    case UDE_FILE_MANAGER_PROMPT_NEW_DIRECTORY:
    case UDE_FILE_MANAGER_PROMPT_NONE:
    default:
        break;
    }

    return true;
}

void ude_fileman_cancel_prompt(ude_file_manager *manager)
{
    if (manager == NULL)
        return;

    manager->prompt_active = false;
    manager->prompt_action = UDE_FILE_MANAGER_PROMPT_NONE;
    manager->prompt_text[0] = '\0';
    ude_fileman_set_status(manager, "Cancelled");
}

bool ude_fileman_apply_prompt(ude_file_manager *manager)
{
    ude_file_manager_prompt_action action;
    char prompt_text[UDE_PATH_CAPACITY];
    bool result = false;

    if (manager == NULL || !manager->prompt_active)
        return false;

    action = manager->prompt_action;
    snprintf(prompt_text, sizeof(prompt_text), "%s", manager->prompt_text);
    manager->prompt_active = false;
    manager->prompt_action = UDE_FILE_MANAGER_PROMPT_NONE;

    switch (action) {
    case UDE_FILE_MANAGER_PROMPT_NEW_FILE:
        result = ude_fileman_create_file(manager, prompt_text);
        break;
    case UDE_FILE_MANAGER_PROMPT_NEW_DIRECTORY:
        result = ude_fileman_create_directory(manager, prompt_text);
        break;
    case UDE_FILE_MANAGER_PROMPT_COPY:
        result = ude_fileman_copy_selected(manager, prompt_text);
        break;
    case UDE_FILE_MANAGER_PROMPT_RENAME:
        result = ude_fileman_rename_selected(manager, prompt_text);
        break;
    case UDE_FILE_MANAGER_PROMPT_DELETE:
        if (prompt_text[0] == 'y' || prompt_text[0] == 'Y')
            result = ude_fileman_delete_selected(manager);
        else
            ude_fileman_set_status(manager, "Delete cancelled");
        break;
    case UDE_FILE_MANAGER_PROMPT_NONE:
    default:
        break;
    }

    manager->prompt_text[0] = '\0';
    return result;
}

void ude_fileman_prompt_append(ude_file_manager *manager, char character)
{
    size_t length;

    if (manager == NULL || !manager->prompt_active || character < 32 || character > 126)
        return;

    length = strlen(manager->prompt_text);
    if (length + 1 >= sizeof(manager->prompt_text))
        return;

    manager->prompt_text[length] = character;
    manager->prompt_text[length + 1] = '\0';
}

void ude_fileman_prompt_backspace(ude_file_manager *manager)
{
    size_t length;

    if (manager == NULL || !manager->prompt_active)
        return;

    length = strlen(manager->prompt_text);
    if (length == 0)
        return;

    manager->prompt_text[length - 1] = '\0';
}
