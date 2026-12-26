/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#ifndef UDE_PLATFORM_H
#define UDE_PLATFORM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define UDE_PATH_CAPACITY 256
#define UDE_DIRECTORY_ENTRY_CAPACITY 128
#define UDE_ERROR_CAPACITY 160

typedef struct ude_directory_entry {
    char name[UDE_PATH_CAPACITY];
    uint32_t inode;
    uint32_t mode;
    uint32_t size;
    bool is_directory;
    bool is_regular;
    bool is_link;
} ude_directory_entry;

typedef struct ude_path_information {
    char name[UDE_PATH_CAPACITY];
    uint32_t inode;
    uint32_t mode;
    uint32_t size;
    uint32_t owner_identifier;
    bool is_directory;
    bool is_regular;
    bool is_link;
} ude_path_information;

typedef struct ude_process {
    int identifier;
    int input_descriptor;
    int output_descriptor;
    bool alive;
    bool is_pty;
    int exit_status;
} ude_process;

typedef struct ude_mount_info {
    char device[16];
    char directory[32];
    uint32_t total_blocks;
    uint32_t free_blocks;
    uint32_t inode_blocks;
    uint32_t free_inodes;
    bool readonly;
} ude_mount_info;

typedef struct ude_display_info {
    int width;
    int height;
    int bits_per_pixel;
    uint64_t physical_address;
} ude_display_info;

typedef struct ude_system_information {
    char system_name[64];
    char release[64];
    char machine[64];
    char login_name[64];
    uint32_t user_identifier;
    uint64_t total_memory_bytes;
    uint64_t detected_memory_bytes;
    uint64_t free_memory_bytes;
    uint64_t used_memory_bytes;
    uint64_t reserved_memory_bytes;
    bool memory_stats_available;
} ude_system_information;

const char *ude_platform_name(void);
uint64_t ude_platform_ticks_milliseconds(void);
void ude_platform_sleep_milliseconds(int milliseconds);
void ude_platform_format_clock(char *buffer, size_t capacity);
bool ude_platform_get_time_info(uint32_t *out_utc_epoch, bool *out_rtc_valid);
int ude_platform_get_tz_offset(void);
void ude_platform_set_tz_offset(int offset_minutes);

bool ude_platform_get_working_directory(char *path, size_t capacity);
bool ude_platform_get_home_directory(char *path, size_t capacity);
bool ude_platform_join_path(char *destination, size_t capacity, const char *directory,
                            const char *name);
bool ude_platform_parent_path(const char *path, char *destination, size_t capacity);
bool ude_platform_is_simple_name(const char *name);

int ude_platform_list_directory(const char *path, ude_directory_entry *entries, int capacity,
                                char *error, size_t error_capacity);
bool ude_platform_get_path_information(const char *path, ude_path_information *information,
                                       char *error, size_t error_capacity);
bool ude_platform_create_directory(const char *path, char *error, size_t error_capacity);
bool ude_platform_remove_file(const char *path, char *error, size_t error_capacity);
bool ude_platform_remove_directory(const char *path, char *error, size_t error_capacity);
bool ude_platform_rename_path(const char *from_path, const char *to_path, char *error,
                              size_t error_capacity);
bool ude_platform_chmod_path(const char *path, int mode, char *error, size_t error_capacity);
bool ude_platform_copy_file(const char *from_path, const char *to_path, char *error,
                            size_t error_capacity);
bool ude_platform_read_file(const char *path, char *buffer, size_t capacity, size_t *out_length,
                            char *error, size_t error_capacity);
bool ude_platform_write_file(const char *path, const char *data, size_t length, char *error,
                             size_t error_capacity);

bool ude_platform_spawn_shell(ude_process *process, const char *working_directory, char *error,
                              size_t error_capacity);
bool ude_platform_spawn_shell_pty(ude_process *process, const char *working_directory,
                                  char *error, size_t error_capacity);
bool ude_platform_process_is_pty(const ude_process *process);
bool ude_platform_run_command(const char *command, char *output, size_t capacity);
int ude_platform_get_mounts(ude_mount_info *mounts, int capacity);
bool ude_platform_get_display_info(ude_display_info *information);
typedef struct ude_ppm_surface {
    const uint8_t *pixels;
    int width;
    int height;
    int pitch;
    int bytes_per_pixel;
    int scale;
} ude_ppm_surface;

bool ude_platform_write_ppm(const char *path, const uint8_t *rgb, int width, int height, int pitch,
                            char *error, size_t error_capacity);
bool ude_platform_write_ppm_scaled(const char *path, const ude_ppm_surface *surface, char *error,
                                   size_t error_capacity);
bool ude_platform_http_get(const char *host, int port, const char *path, char *response,
                           size_t capacity, char *error, size_t error_capacity);
int ude_platform_process_read(ude_process *process, char *buffer, size_t capacity);
int ude_platform_process_write(ude_process *process, const char *buffer, size_t length);
bool ude_platform_process_alive(ude_process *process);
void ude_platform_process_close(ude_process *process);

bool ude_platform_get_system_information(ude_system_information *information);

#define UDE_PLATFORM_MAX_ACCOUNTS 16

typedef struct ude_account_entry {
    char username[32];
    bool is_admin;
} ude_account_entry;

bool ude_platform_authenticate(const char *username, const char *password);
int ude_platform_list_accounts(ude_account_entry *accounts, int max_accounts);
bool ude_platform_set_password(const char *username, const char *password);
bool ude_platform_create_account(const char *username, const char *password,
                                 bool is_admin);

void ude_clipboard_set(const char *text);
const char *ude_clipboard_get(void);

void ude_trash_set_directory(const char *path);
const char *ude_trash_get_directory(void);

#endif
