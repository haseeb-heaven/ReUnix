/* ReUnix project code; not part of original Research Unix V7. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "ude/ude_fileman.h"
#include "ude/ude_platform.h"

#include "test_harness.h"

static bool write_test_file(const char *path, const char *contents)
{
    FILE *file = fopen(path, "wb");

    if (file == NULL)
        return false;

    bool written = fputs(contents, file) >= 0;
    return fclose(file) == 0 && written;
}

static bool read_test_file(const char *path, char *buffer, size_t capacity)
{
    FILE *file = fopen(path, "rb");
    size_t bytes_read;

    if (file == NULL)
        return false;

    bytes_read = fread(buffer, 1, capacity - 1, file);
    buffer[bytes_read] = '\0';
    fclose(file);
    return true;
}

static void test_path_helpers(void)
{
    char path[UDE_PATH_CAPACITY];

    UDE_CHECK(ude_platform_join_path(path, sizeof(path), "/", "etc"));
    UDE_CHECK(strcmp(path, "/etc") == 0);
    UDE_CHECK(ude_platform_join_path(path, sizeof(path), "/usr", "bin"));
    UDE_CHECK(strcmp(path, "/usr/bin") == 0);
    UDE_CHECK(ude_platform_join_path(path, sizeof(path), "/usr/", "bin"));
    UDE_CHECK(strcmp(path, "/usr/bin") == 0);
    UDE_CHECK(ude_platform_join_path(path, sizeof(path), "/usr", "/absolute"));
    UDE_CHECK(strcmp(path, "/absolute") == 0);
    UDE_CHECK(!ude_platform_join_path(path, 4, "/usr", "local"));

    UDE_CHECK(ude_platform_parent_path("/usr/bin", path, sizeof(path)));
    UDE_CHECK(strcmp(path, "/usr") == 0);
    UDE_CHECK(ude_platform_parent_path("/usr", path, sizeof(path)));
    UDE_CHECK(strcmp(path, "/") == 0);
    UDE_CHECK(ude_platform_parent_path("/", path, sizeof(path)));
    UDE_CHECK(strcmp(path, "/") == 0);
    UDE_CHECK(!ude_platform_parent_path("relative", path, sizeof(path)));

    UDE_CHECK(ude_platform_is_simple_name("notes.txt"));
    UDE_CHECK(ude_platform_is_simple_name("a"));
    UDE_CHECK(!ude_platform_is_simple_name(""));
    UDE_CHECK(!ude_platform_is_simple_name("."));
    UDE_CHECK(!ude_platform_is_simple_name(".."));
    UDE_CHECK(!ude_platform_is_simple_name("a/b"));
}

static void test_directory_operations(void)
{
    char template_path[UDE_PATH_CAPACITY];
    char first_file[UDE_PATH_CAPACITY];
    char second_file[UDE_PATH_CAPACITY];
    char copied_file[UDE_PATH_CAPACITY];
    char renamed_file[UDE_PATH_CAPACITY];
    char created_directory[UDE_PATH_CAPACITY];
    char subdirectory[UDE_PATH_CAPACITY];
    char nested_file[UDE_PATH_CAPACITY];
    ude_file_manager manager;
    ude_directory_entry entries[UDE_DIRECTORY_ENTRY_CAPACITY];
    ude_path_information information;
    char error[UDE_ERROR_CAPACITY] = {0};
    char contents[64];

    snprintf(template_path, sizeof(template_path), "%s/fileman-XXXXXX", UDE_TEST_OUTPUT_DIR);
    UDE_CHECK(mkdtemp(template_path) != NULL);
    if (strstr(template_path, "XXXXXX") != NULL)
        return;

    UDE_CHECK(ude_platform_join_path(first_file, sizeof(first_file), template_path,
                                     "alpha.txt"));
    UDE_CHECK(ude_platform_join_path(second_file, sizeof(second_file), template_path,
                                     "zeta.txt"));
    UDE_CHECK(ude_platform_join_path(subdirectory, sizeof(subdirectory), template_path,
                                     "folder"));
    UDE_CHECK(write_test_file(first_file, "alpha contents\n"));
    UDE_CHECK(write_test_file(second_file, "zeta contents\n"));
    UDE_CHECK(ude_platform_create_directory(subdirectory, error, sizeof(error)));

    UDE_CHECK_EQUAL_INT(3, ude_platform_list_directory(template_path, entries,
                                                       UDE_DIRECTORY_ENTRY_CAPACITY, error,
                                                       sizeof(error)));
    UDE_CHECK(entries[0].is_directory);
    UDE_CHECK(strcmp(entries[0].name, "folder") == 0);
    UDE_CHECK(strcmp(entries[1].name, "alpha.txt") == 0);
    UDE_CHECK(strcmp(entries[2].name, "zeta.txt") == 0);

    UDE_CHECK(ude_platform_get_path_information(first_file, &information, error, sizeof(error)));
    UDE_CHECK(strcmp(information.name, "alpha.txt") == 0);
    UDE_CHECK(information.is_regular);
    UDE_CHECK(information.size == strlen("alpha contents\n"));
    UDE_CHECK((information.mode & 0170000) == 0100000);

    UDE_CHECK(ude_fileman_initialize(&manager, template_path));
    UDE_CHECK_EQUAL_INT(3, manager.entry_count);
    UDE_CHECK(strcmp(manager.current_path, template_path) == 0);

    UDE_CHECK(ude_fileman_set_selection(&manager, 1));
    UDE_CHECK(ude_fileman_copy_selected(&manager, "alpha.copy"));
    UDE_CHECK(ude_platform_join_path(copied_file, sizeof(copied_file), template_path,
                                     "alpha.copy"));
    UDE_CHECK(read_test_file(copied_file, contents, sizeof(contents)));
    UDE_CHECK(strcmp(contents, "alpha contents\n") == 0);

    UDE_CHECK(ude_fileman_rename_selected(&manager, "renamed.txt"));
    UDE_CHECK(ude_platform_join_path(renamed_file, sizeof(renamed_file), template_path,
                                     "renamed.txt"));
    UDE_CHECK(access(copied_file, F_OK) != 0);
    UDE_CHECK(access(renamed_file, F_OK) == 0);

    UDE_CHECK(ude_fileman_create_directory(&manager, "created"));
    UDE_CHECK(ude_platform_join_path(created_directory, sizeof(created_directory), template_path,
                                     "created"));
    UDE_CHECK(access(created_directory, F_OK) == 0);
    UDE_CHECK(!ude_fileman_create_directory(&manager, "bad/name"));
    UDE_CHECK(!ude_fileman_create_directory(&manager, ""));

    int folder_index = -1;
    ude_fileman_refresh(&manager);
    for (int index = 0; index < manager.entry_count; index++) {
        if (strcmp(manager.entries[index].name, "folder") == 0)
            folder_index = index;
    }
    UDE_CHECK(folder_index >= 0);
    UDE_CHECK(ude_fileman_set_selection(&manager, folder_index));
    UDE_CHECK(ude_fileman_activate_selection(&manager));
    UDE_CHECK(strcmp(manager.current_path, subdirectory) == 0);
    UDE_CHECK_EQUAL_INT(0, manager.entry_count);
    UDE_CHECK(ude_fileman_go_up(&manager));
    UDE_CHECK(strcmp(manager.current_path, template_path) == 0);

    UDE_CHECK(ude_fileman_navigate(&manager, "/definitely/not/a/directory") == false);
    UDE_CHECK(strcmp(manager.current_path, template_path) == 0);

    ude_fileman_refresh(&manager);
    for (int index = 0; index < manager.entry_count; index++) {
        if (strcmp(manager.entries[index].name, "renamed.txt") == 0) {
            UDE_CHECK(ude_fileman_set_selection(&manager, index));
            break;
        }
    }
    UDE_CHECK(ude_fileman_delete_selected(&manager));
    UDE_CHECK(access(renamed_file, F_OK) != 0);

    UDE_CHECK(ude_fileman_begin_prompt(&manager,
                                       UDE_FILE_MANAGER_PROMPT_NEW_DIRECTORY));
    ude_fileman_prompt_append(&manager, 't');
    ude_fileman_prompt_append(&manager, 'y');
    ude_fileman_prompt_append(&manager, 'p');
    ude_fileman_prompt_append(&manager, 'e');
    UDE_CHECK(ude_fileman_apply_prompt(&manager));
    UDE_CHECK(ude_platform_join_path(nested_file, sizeof(nested_file), template_path, "type"));
    UDE_CHECK(access(nested_file, F_OK) == 0);

    UDE_CHECK(ude_fileman_begin_prompt(&manager, UDE_FILE_MANAGER_PROMPT_COPY));
    UDE_CHECK(manager.prompt_text[0] != '\0');
    ude_fileman_cancel_prompt(&manager);
    UDE_CHECK(!manager.prompt_active);

    ude_fileman_refresh(&manager);
    for (int index = 0; index < manager.entry_count; index++) {
        if (strcmp(manager.entries[index].name, "alpha.txt") == 0) {
            UDE_CHECK(ude_fileman_set_selection(&manager, index));
            break;
        }
    }
    UDE_CHECK(ude_fileman_begin_prompt(&manager, UDE_FILE_MANAGER_PROMPT_DELETE));
    ude_fileman_prompt_append(&manager, 'n');
    UDE_CHECK(!ude_fileman_apply_prompt(&manager));
    UDE_CHECK(access(first_file, F_OK) == 0);

    ude_fileman_set_status(&manager, "Status message");
    UDE_CHECK(strcmp(manager.status, "Status message") == 0);

    (void)ude_platform_remove_file(first_file, error, sizeof(error));
    (void)ude_platform_remove_file(second_file, error, sizeof(error));
    (void)ude_platform_remove_directory(created_directory, error, sizeof(error));
    (void)ude_platform_remove_directory(nested_file, error, sizeof(error));
    (void)ude_platform_remove_directory(subdirectory, error, sizeof(error));
    (void)rmdir(template_path);
}

static void test_system_helpers(void)
{
    ude_system_information information;
    char clock_text[16];
    char path[UDE_PATH_CAPACITY];

    UDE_CHECK(ude_platform_name() != NULL);
    UDE_CHECK(ude_platform_ticks_milliseconds() != 0);
    UDE_CHECK(ude_platform_get_working_directory(path, sizeof(path)));
    UDE_CHECK(path[0] == '/');
    UDE_CHECK(ude_platform_get_home_directory(path, sizeof(path)));
    UDE_CHECK(path[0] == '/');

    ude_platform_format_clock(clock_text, sizeof(clock_text));
    UDE_CHECK(strlen(clock_text) >= 4);

    UDE_CHECK(ude_platform_get_system_information(&information));
    UDE_CHECK(information.system_name[0] != '\0');
    UDE_CHECK(information.machine[0] != '\0');
    UDE_CHECK(information.login_name[0] != '\0');

    ude_platform_sleep_milliseconds(1);
}

void ude_test_platform_and_file_manager(void)
{
    test_path_helpers();
    test_directory_operations();
    test_system_helpers();
}
