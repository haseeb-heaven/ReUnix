/* ReUnix project code; not part of original Research Unix V7. */

#include "ude/ude_fileman.h"
#include "ude/utrash.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char ude_fileman_lower(char character)
{
    if (character >= 'A' && character <= 'Z')
        return (char)(character - 'A' + 'a');
    return character;
}

static bool ude_fileman_name_matches(const char *name, const char *filter)
{
    size_t filter_length = strlen(filter);

    if (filter_length == 0)
        return true;
    for (size_t start = 0; name[start] != '\0'; start++) {
        size_t index = 0;

        while (index < filter_length && name[start + index] != '\0' &&
               ude_fileman_lower(name[start + index]) == ude_fileman_lower(filter[index])) {
            index++;
        }
        if (index == filter_length)
            return true;
    }
    return false;
}

static void ude_fileman_apply_filter(ude_file_manager *manager)
{
    int write_index = 0;

    if (manager->filter[0] == '\0')
        return;
    for (int read_index = 0; read_index < manager->entry_count; read_index++) {
        if (ude_fileman_name_matches(manager->entries[read_index].name, manager->filter)) {
            if (write_index != read_index)
                manager->entries[write_index] = manager->entries[read_index];
            write_index++;
        }
    }
    manager->entry_count = write_index;
}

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
    ude_fileman_apply_filter(manager);
    if (manager->selected_index >= manager->entry_count)
        manager->selected_index = manager->entry_count > 0 ? manager->entry_count - 1 : 0;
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
    manager->filter[0] = '\0';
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

typedef struct ude_file_clipboard_state {
    bool has_item;
    char source_path[UDE_PATH_CAPACITY];
    char name[UDE_PATH_CAPACITY];
    bool is_directory;
} ude_file_clipboard_state;

static ude_file_clipboard_state file_clipboard;

static bool copy_directory_recursive(const char *src_dir, const char *dst_dir, int depth,
                                   char *error, size_t error_capacity)
{
    ude_directory_entry entries[UDE_DIRECTORY_ENTRY_CAPACITY];
    int count;
    size_t slen = strlen(src_dir);

    if (depth > 8) {
        snprintf(error, error_capacity, "Directory nesting too deep");
        return false;
    }
    if (strncmp(dst_dir, src_dir, slen) == 0 &&
        (dst_dir[slen] == '/' || dst_dir[slen] == '\0')) {
        snprintf(error, error_capacity, "Cannot copy folder into itself");
        return false;
    }

    (void)ude_platform_create_directory(dst_dir, error, error_capacity);
    count = ude_platform_list_directory(src_dir, entries, UDE_DIRECTORY_ENTRY_CAPACITY,
                                        error, error_capacity);
    if (count < 0)
        return false;

    for (int i = 0; i < count; i++) {
        char child_src[UDE_PATH_CAPACITY];
        char child_dst[UDE_PATH_CAPACITY];

        if (strcmp(entries[i].name, ".") == 0 || strcmp(entries[i].name, "..") == 0)
            continue;
        if (!ude_platform_join_path(child_src, sizeof(child_src), src_dir, entries[i].name) ||
            !ude_platform_join_path(child_dst, sizeof(child_dst), dst_dir, entries[i].name)) {
            snprintf(error, error_capacity, "Path is too long");
            return false;
        }
        if (entries[i].is_directory) {
            if (!copy_directory_recursive(child_src, child_dst, depth + 1, error, error_capacity))
                return false;
        } else {
            if (!ude_platform_copy_file(child_src, child_dst, error, error_capacity))
                return false;
        }
    }
    return true;
}

bool ude_fileman_copy_to_clipboard(ude_file_manager *manager)
{
    const ude_directory_entry *entry;
    char full_path[UDE_PATH_CAPACITY];
    char status[UDE_FILE_MANAGER_STATUS_CAPACITY];

    if (manager == NULL)
        return false;

    entry = ude_fileman_selected_entry(manager);
    if (entry == NULL || strcmp(entry->name, ".") == 0 || strcmp(entry->name, "..") == 0) {
        ude_fileman_set_status(manager, "Select a file or folder to copy");
        return false;
    }

    if (!ude_platform_join_path(full_path, sizeof(full_path), manager->current_path, entry->name)) {
        ude_fileman_set_status(manager, "Path is too long");
        return false;
    }

    file_clipboard.has_item = true;
    snprintf(file_clipboard.source_path, sizeof(file_clipboard.source_path), "%s", full_path);
    snprintf(file_clipboard.name, sizeof(file_clipboard.name), "%s", entry->name);
    file_clipboard.is_directory = entry->is_directory;
    ude_clipboard_set(full_path);
    snprintf(status, sizeof(status), "Copied %.20s: %.150s",
             entry->is_directory ? "folder" : "file", entry->name);
    ude_fileman_set_status(manager, status);
    return true;
}

bool ude_fileman_paste_from_clipboard(ude_file_manager *manager)
{
    char target_name[UDE_PATH_CAPACITY];
    char dst_path[UDE_PATH_CAPACITY];
    char error[UDE_ERROR_CAPACITY] = {0};
    char status[UDE_FILE_MANAGER_STATUS_CAPACITY];
    bool ok;

    if (manager == NULL)
        return false;

    if (!file_clipboard.has_item) {
        ude_fileman_set_status(manager, "Clipboard has no file or folder");
        return false;
    }

    snprintf(target_name, sizeof(target_name), "%s", file_clipboard.name);
    if (!ude_platform_join_path(dst_path, sizeof(dst_path), manager->current_path, target_name)) {
        ude_fileman_set_status(manager, "Path is too long");
        return false;
    }

    if (strcmp(dst_path, file_clipboard.source_path) == 0) {
        snprintf(target_name, sizeof(target_name), "%.250s.copy", file_clipboard.name);
        if (!ude_platform_join_path(dst_path, sizeof(dst_path), manager->current_path, target_name)) {
            ude_fileman_set_status(manager, "Path is too long");
            return false;
        }
    }

    if (file_clipboard.is_directory) {
        ok = copy_directory_recursive(file_clipboard.source_path, dst_path, 0,
                                      error, sizeof(error));
    } else {
        ok = ude_platform_copy_file(file_clipboard.source_path, dst_path, error, sizeof(error));
    }

    if (!ok) {
        ude_fileman_set_status(manager, error[0] != '\0' ? error : "Paste failed");
        return false;
    }

    ude_fileman_refresh(manager);
    ude_fileman_select_name(manager, target_name);
    snprintf(status, sizeof(status), "Pasted: %.170s", target_name);
    ude_fileman_set_status(manager, status);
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

    {
        const char *trash_dir = ude_trash_get_directory();
        bool in_trash = (strcmp(manager->current_path, trash_dir) == 0);

        if (!in_trash && trash_dir[0] != '\0') {
            char trash_path[UDE_PATH_CAPACITY];
            char mkerr[UDE_ERROR_CAPACITY] = {0};
            (void)ude_platform_create_directory(trash_dir, mkerr, sizeof(mkerr));
            if (!ude_platform_join_path(trash_path, sizeof(trash_path), trash_dir,
                                        entry->name)) {
                ude_fileman_set_status(manager, "Trash path is too long");
                return false;
            }
            if (!ude_platform_rename_path(target_path, trash_path, error, sizeof(error))) {
                /* Never fall back to permanent deletion when the move fails:
                 * a name collision or a cross-device directory would silently
                 * destroy the entry. */
                ude_fileman_set_status(manager, error);
                return false;
            }
            {
                char meta_error[UDE_ERROR_CAPACITY] = {0};
                if (!utrash_record(trash_dir, entry->name, target_path, meta_error,
                                   sizeof(meta_error))) {
                    ude_fileman_set_status(manager, "Moved to Trash (no restore metadata)");
                }
            }
            removed = true;
        } else if (entry->is_directory) {
            removed = ude_platform_remove_directory(target_path, error, sizeof(error));
        } else {
            removed = ude_platform_remove_file(target_path, error, sizeof(error));
        }
    }

    if (!removed) {
        ude_fileman_set_status(manager, error);
        return false;
    }

    ude_fileman_refresh(manager);
    ude_fileman_set_status(manager, entry->is_directory ? "Directory deleted" : "Moved to Trash");
    return true;
}

bool ude_fileman_set_filter(ude_file_manager *manager, const char *filter)
{
    if (manager == NULL)
        return false;

    snprintf(manager->filter, sizeof(manager->filter), "%s", filter != NULL ? filter : "");
    if (!ude_fileman_refresh(manager))
        return false;
    ude_fileman_set_status(manager, manager->filter[0] != '\0' ? "Search filter applied"
                                                               : "Search filter cleared");
    return true;
}

bool ude_fileman_chmod_selected(ude_file_manager *manager, int mode)
{
    const ude_directory_entry *entry;
    char target_path[UDE_PATH_CAPACITY];
    char error[UDE_ERROR_CAPACITY] = {0};
    char status[UDE_FILE_MANAGER_STATUS_CAPACITY];

    if (manager == NULL)
        return false;
    entry = ude_fileman_selected_entry(manager);
    if (entry == NULL) {
        ude_fileman_set_status(manager, "Select an entry to change permissions");
        return false;
    }
    if (!ude_platform_join_path(target_path, sizeof(target_path), manager->current_path,
                                entry->name)) {
        ude_fileman_set_status(manager, "Path is too long");
        return false;
    }
    if (!ude_platform_chmod_path(target_path, mode, error, sizeof(error))) {
        ude_fileman_set_status(manager, error[0] != '\0' ? error : "chmod failed");
        return false;
    }
    snprintf(status, sizeof(status), "Permissions changed: %.120s (%o)", entry->name, mode);
    ude_fileman_refresh(manager);
    ude_fileman_set_status(manager, status);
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
        action != UDE_FILE_MANAGER_PROMPT_NEW_FILE &&
        action != UDE_FILE_MANAGER_PROMPT_SEARCH && entry == NULL) {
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
        snprintf(manager->prompt_text, sizeof(manager->prompt_text), "%.250s.copy", entry->name);
        break;
    case UDE_FILE_MANAGER_PROMPT_RENAME:
        snprintf(manager->prompt_text, sizeof(manager->prompt_text), "%s", entry->name);
        break;
    case UDE_FILE_MANAGER_PROMPT_DELETE:
        snprintf(manager->status, sizeof(manager->status), "Delete %.150s? Type y or n",
                 entry->name);
        break;
    case UDE_FILE_MANAGER_PROMPT_SEARCH:
        snprintf(manager->prompt_text, sizeof(manager->prompt_text), "%s", manager->filter);
        ude_fileman_set_status(manager, "Search name in this folder (empty clears)");
        break;
    case UDE_FILE_MANAGER_PROMPT_CHMOD:
        snprintf(manager->prompt_text, sizeof(manager->prompt_text), "%o", entry->mode & 0777);
        ude_fileman_set_status(manager, "Enter permissions in octal (for example 644)");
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
    case UDE_FILE_MANAGER_PROMPT_SEARCH:
        result = ude_fileman_set_filter(manager, prompt_text);
        break;
    case UDE_FILE_MANAGER_PROMPT_CHMOD: {
        int mode = 0;
        bool valid = prompt_text[0] != '\0';

        for (size_t index = 0; prompt_text[index] != '\0'; index++) {
            char digit = prompt_text[index];

            if (digit == '0' && index == 0 && prompt_text[1] != '\0')
                continue;
            if (digit < '0' || digit > '7') {
                valid = false;
                break;
            }
            mode = mode * 8 + (digit - '0');
        }
        if (valid && mode >= 0 && mode <= 0777) {
            result = ude_fileman_chmod_selected(manager, mode);
        } else {
            ude_fileman_set_status(manager, "Invalid mode: use octal 644, 755, ...");
        }
        break;
    }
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

#define UDE_RZA_MAX_RAW 16384U
#define UDE_RZA_MAX_BUF 33280U

static void rza_put_u32(uint8_t *dst, uint32_t v)
{
    dst[0] = (uint8_t)(v & 0xffU);
    dst[1] = (uint8_t)((v >> 8) & 0xffU);
    dst[2] = (uint8_t)((v >> 16) & 0xffU);
    dst[3] = (uint8_t)((v >> 24) & 0xffU);
}

static uint32_t rza_get_u32(const uint8_t *src)
{
    return (uint32_t)src[0] | ((uint32_t)src[1] << 8) |
           ((uint32_t)src[2] << 16) | ((uint32_t)src[3] << 24);
}

static size_t rza_rle_encode(const uint8_t *in, size_t in_len, uint8_t *out, size_t out_cap)
{
    size_t i = 0;
    size_t o = 0;
    while (i < in_len) {
        uint8_t val = in[i];
        size_t run = 1;
        while (i + run < in_len && in[i + run] == val && run < 255U) {
            run++;
        }
        if (o + 2 > out_cap) {
            return (size_t)-1;
        }
        out[o++] = (uint8_t)run;
        out[o++] = val;
        i += run;
    }
    return o;
}

static bool rza_rle_decode(const uint8_t *in, size_t in_len, uint8_t *out, size_t orig_len)
{
    size_t i = 0;
    size_t o = 0;
    while (i + 1 < in_len && o < orig_len) {
        size_t run = (size_t)in[i++];
        uint8_t val = in[i++];
        if (run == 0 || o + run > orig_len) {
            return false;
        }
        for (size_t k = 0; k < run; k++) {
            out[o++] = val;
        }
    }
    return (i == in_len && o == orig_len);
}

bool ude_fileman_compress_selected(ude_file_manager *manager)
{
    const ude_directory_entry *entry;
    char src_path[UDE_PATH_CAPACITY];
    char dst_name[64];
    char dst_path[UDE_PATH_CAPACITY];
    char error[UDE_ERROR_CAPACITY] = {0};
    uint8_t *raw_buf;
    uint8_t *out_buf;

    if (manager == NULL) {
        return false;
    }
    entry = ude_fileman_selected_entry(manager);
    if (entry == NULL) {
        ude_fileman_set_status(manager, "No entry selected");
        return false;
    }
    if (!ude_platform_join_path(src_path, sizeof(src_path), manager->current_path, entry->name)) {
        ude_fileman_set_status(manager, "Path is too long");
        return false;
    }
    snprintf(dst_name, sizeof(dst_name), "%.56s.rza", entry->name);
    if (!ude_platform_join_path(dst_path, sizeof(dst_path), manager->current_path, dst_name)) {
        ude_fileman_set_status(manager, "Archive path too long");
        return false;
    }

    raw_buf = (uint8_t *)malloc(UDE_RZA_MAX_RAW);
    out_buf = (uint8_t *)malloc(UDE_RZA_MAX_BUF);
    if (raw_buf == NULL || out_buf == NULL) {
        free(raw_buf);
        free(out_buf);
        ude_fileman_set_status(manager, "Out of memory");
        return false;
    }

    if (!entry->is_directory) {
        size_t raw_len = 0;
        size_t enc_len;
        size_t nlen = strlen(entry->name);
        size_t pos = 0;

        if (nlen == 0 || nlen > 60) {
            free(raw_buf);
            free(out_buf);
            ude_fileman_set_status(manager, "Filename too long");
            return false;
        }
        if (!ude_platform_read_file(src_path, (char *)raw_buf, UDE_RZA_MAX_RAW, &raw_len,
                                    error, sizeof(error))) {
            free(raw_buf);
            free(out_buf);
            ude_fileman_set_status(manager, error[0] ? error : "Read failed");
            return false;
        }
        memcpy(out_buf + pos, "RZA1", 4);
        pos += 4;
        out_buf[pos++] = (uint8_t)nlen;
        memcpy(out_buf + pos, entry->name, nlen);
        pos += nlen;
        rza_put_u32(out_buf + pos, (uint32_t)raw_len);
        pos += 4;
        enc_len = rza_rle_encode(raw_buf, raw_len, out_buf + pos, UDE_RZA_MAX_BUF - pos);
        if (enc_len == (size_t)-1) {
            free(raw_buf);
            free(out_buf);
            ude_fileman_set_status(manager, "File too large to compress");
            return false;
        }
        pos += enc_len;
        if (!ude_platform_write_file(dst_path, (const char *)out_buf, pos, error, sizeof(error))) {
            free(raw_buf);
            free(out_buf);
            ude_fileman_set_status(manager, error[0] ? error : "Write failed");
            return false;
        }
        free(raw_buf);
        free(out_buf);
        ude_fileman_refresh(manager);
        ude_fileman_select_name(manager, dst_name);
        snprintf(manager->status, sizeof(manager->status), "Compressed -> %s", dst_name);
        return true;
    } else {
        ude_directory_entry dir_items[24];
        int dir_count = ude_platform_list_directory(src_path, dir_items, 24, error, sizeof(error));
        uint16_t packed = 0;
        size_t pos = 6; /* "RZA2" + u16 count */

        if (dir_count < 0) {
            free(raw_buf);
            free(out_buf);
            ude_fileman_set_status(manager, error[0] ? error : "Cannot list folder");
            return false;
        }
        memcpy(out_buf, "RZA2", 4);
        for (int i = 0; i < dir_count && packed < 16U; i++) {
            char child_path[UDE_PATH_CAPACITY];
            size_t raw_len = 0;
            size_t enc_len;
            size_t nlen;
            if (dir_items[i].is_directory || strcmp(dir_items[i].name, ".") == 0 ||
                strcmp(dir_items[i].name, "..") == 0) {
                continue;
            }
            nlen = strlen(dir_items[i].name);
            if (nlen == 0 || nlen > 60) {
                continue;
            }
            if (!ude_platform_join_path(child_path, sizeof(child_path), src_path,
                                        dir_items[i].name)) {
                continue;
            }
            if (!ude_platform_read_file(child_path, (char *)raw_buf, UDE_RZA_MAX_RAW, &raw_len,
                                        error, sizeof(error))) {
                continue;
            }
            if (pos + 1 + nlen + 8 >= UDE_RZA_MAX_BUF) {
                break;
            }
            out_buf[pos++] = (uint8_t)nlen;
            memcpy(out_buf + pos, dir_items[i].name, nlen);
            pos += nlen;
            rza_put_u32(out_buf + pos, (uint32_t)raw_len);
            pos += 4;
            enc_len = rza_rle_encode(raw_buf, raw_len, out_buf + pos + 4,
                                     UDE_RZA_MAX_BUF - (pos + 4));
            if (enc_len == (size_t)-1) {
                pos -= (1 + nlen + 4);
                break;
            }
            rza_put_u32(out_buf + pos, (uint32_t)enc_len);
            pos += 4 + enc_len;
            packed++;
        }
        out_buf[4] = (uint8_t)(packed & 0xffU);
        out_buf[5] = (uint8_t)((packed >> 8) & 0xffU);
        if (!ude_platform_write_file(dst_path, (const char *)out_buf, pos, error, sizeof(error))) {
            free(raw_buf);
            free(out_buf);
            ude_fileman_set_status(manager, error[0] ? error : "Write failed");
            return false;
        }
        free(raw_buf);
        free(out_buf);
        ude_fileman_refresh(manager);
        ude_fileman_select_name(manager, dst_name);
        snprintf(manager->status, sizeof(manager->status), "Archived %u files -> %s",
                 (unsigned int)packed, dst_name);
        return true;
    }
}

bool ude_fileman_extract_selected(ude_file_manager *manager)
{
    const ude_directory_entry *entry;
    char src_path[UDE_PATH_CAPACITY];
    char error[UDE_ERROR_CAPACITY] = {0};
    uint8_t *in_buf;
    uint8_t *raw_buf;
    size_t in_len = 0;

    if (manager == NULL) {
        return false;
    }
    entry = ude_fileman_selected_entry(manager);
    if (entry == NULL || entry->is_directory) {
        ude_fileman_set_status(manager, "Select an .rza archive file");
        return false;
    }
    if (!ude_platform_join_path(src_path, sizeof(src_path), manager->current_path, entry->name)) {
        ude_fileman_set_status(manager, "Path is too long");
        return false;
    }

    in_buf = (uint8_t *)malloc(UDE_RZA_MAX_BUF);
    raw_buf = (uint8_t *)malloc(UDE_RZA_MAX_RAW);
    if (in_buf == NULL || raw_buf == NULL) {
        free(in_buf);
        free(raw_buf);
        ude_fileman_set_status(manager, "Out of memory");
        return false;
    }
    if (!ude_platform_read_file(src_path, (char *)in_buf, UDE_RZA_MAX_BUF, &in_len,
                                error, sizeof(error)) || in_len < 6) {
        free(in_buf);
        free(raw_buf);
        ude_fileman_set_status(manager, "Unable to read archive");
        return false;
    }

    if (memcmp(in_buf, "RZA1", 4) == 0) {
        size_t pos = 4;
        uint8_t nlen = in_buf[pos++];
        char name[64];
        uint32_t orig_len;
        char out_path[UDE_PATH_CAPACITY];

        if (nlen == 0 || nlen > 60 || pos + nlen + 4 > in_len) {
            free(in_buf);
            free(raw_buf);
            ude_fileman_set_status(manager, "Corrupt RZA1 archive");
            return false;
        }
        memcpy(name, in_buf + pos, nlen);
        name[nlen] = '\0';
        pos += nlen;
        orig_len = rza_get_u32(in_buf + pos);
        pos += 4;
        if (orig_len > UDE_RZA_MAX_RAW ||
            !rza_rle_decode(in_buf + pos, in_len - pos, raw_buf, orig_len) ||
            !ude_platform_join_path(out_path, sizeof(out_path), manager->current_path, name) ||
            !ude_platform_write_file(out_path, (const char *)raw_buf, orig_len,
                                     error, sizeof(error))) {
            free(in_buf);
            free(raw_buf);
            ude_fileman_set_status(manager, "Extract failed");
            return false;
        }
        free(in_buf);
        free(raw_buf);
        ude_fileman_refresh(manager);
        ude_fileman_select_name(manager, name);
        snprintf(manager->status, sizeof(manager->status), "Extracted %s", name);
        return true;
    }

    if (memcmp(in_buf, "RZA2", 4) == 0) {
        uint16_t count = (uint16_t)in_buf[4] | ((uint16_t)in_buf[5] << 8);
        size_t pos = 6;
        char dir_name[64];
        char dir_path[UDE_PATH_CAPACITY];
        size_t elen = strlen(entry->name);
        uint16_t extracted = 0;

        snprintf(dir_name, sizeof(dir_name), "%.63s", entry->name);
        if (elen > 4 && strcmp(dir_name + elen - 4, ".rza") == 0) {
            dir_name[elen - 4] = '\0';
        } else {
            snprintf(dir_name, sizeof(dir_name), "%.52s_extracted", entry->name);
        }
        if (!ude_platform_join_path(dir_path, sizeof(dir_path), manager->current_path, dir_name)) {
            free(in_buf);
            free(raw_buf);
            ude_fileman_set_status(manager, "Directory path too long");
            return false;
        }
        (void)ude_platform_create_directory(dir_path, error, sizeof(error));

        for (uint16_t i = 0; i < count && pos + 9 <= in_len; i++) {
            uint8_t nlen = in_buf[pos++];
            char cname[64];
            uint32_t orig_len;
            uint32_t enc_len;
            char cpath[UDE_PATH_CAPACITY];

            if (nlen == 0 || nlen > 60 || pos + nlen + 8 > in_len) {
                break;
            }
            memcpy(cname, in_buf + pos, nlen);
            cname[nlen] = '\0';
            pos += nlen;
            orig_len = rza_get_u32(in_buf + pos);
            enc_len = rza_get_u32(in_buf + pos + 4);
            pos += 8;
            if (pos + enc_len > in_len || orig_len > UDE_RZA_MAX_RAW) {
                break;
            }
            if (rza_rle_decode(in_buf + pos, enc_len, raw_buf, orig_len) &&
                ude_platform_join_path(cpath, sizeof(cpath), dir_path, cname) &&
                ude_platform_write_file(cpath, (const char *)raw_buf, orig_len,
                                        error, sizeof(error))) {
                extracted++;
            }
            pos += enc_len;
        }
        free(in_buf);
        free(raw_buf);
        ude_fileman_refresh(manager);
        ude_fileman_select_name(manager, dir_name);
        snprintf(manager->status, sizeof(manager->status), "Extracted %u files -> %s",
                 (unsigned int)extracted, dir_name);
        return true;
    }

    free(in_buf);
    free(raw_buf);
    ude_fileman_set_status(manager, "Not a valid .rza archive");
    return false;
}
