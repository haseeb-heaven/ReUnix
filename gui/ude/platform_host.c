/* ReUnix project code; not part of original AT&T Bell Labs Unix V7. */

#include "ude/ude_platform.h"

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pwd.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static void ude_platform_set_error(char *error, size_t error_capacity, const char *message)
{
    if (error == NULL || error_capacity == 0)
        return;

    if (message == NULL)
        message = "unknown error";
    snprintf(error, error_capacity, "%s", message);
}

static void ude_platform_set_errno_error(char *error, size_t error_capacity, const char *prefix,
                                         const char *path)
{
    if (error == NULL || error_capacity == 0)
        return;

    snprintf(error, error_capacity, "%s%s: %s", prefix, path != NULL ? path : "", strerror(errno));
}

static int ude_platform_entry_compare(const void *left_pointer, const void *right_pointer)
{
    const ude_directory_entry *left_entry = (const ude_directory_entry *)left_pointer;
    const ude_directory_entry *right_entry = (const ude_directory_entry *)right_pointer;

    if (left_entry->is_directory != right_entry->is_directory)
        return left_entry->is_directory ? -1 : 1;

    return strcmp(left_entry->name, right_entry->name);
}

const char *ude_platform_name(void)
{
    return "host-preview";
}

uint64_t ude_platform_ticks_milliseconds(void)
{
    struct timespec current_time;

    if (clock_gettime(CLOCK_MONOTONIC, &current_time) != 0)
        return 0;

    return (uint64_t)current_time.tv_sec * 1000U + (uint64_t)current_time.tv_nsec / 1000000U;
}

void ude_platform_sleep_milliseconds(int milliseconds)
{
    struct timespec requested;
    struct timespec remaining;

    if (milliseconds <= 0)
        return;

    requested.tv_sec = milliseconds / 1000;
    requested.tv_nsec = (long)(milliseconds % 1000) * 1000000L;

    while (nanosleep(&requested, &remaining) != 0 && errno == EINTR)
        requested = remaining;
}

void ude_platform_format_clock(char *buffer, size_t capacity)
{
    time_t current_time;
    struct tm local_time;

    if (buffer == NULL || capacity == 0)
        return;

    current_time = time(NULL);
    if (current_time == (time_t)-1 || localtime_r(&current_time, &local_time) == NULL) {
        snprintf(buffer, capacity, "--:--");
        return;
    }

    if (strftime(buffer, capacity, "%H:%M", &local_time) == 0)
        snprintf(buffer, capacity, "--:--");
}

static bool host_tz_overridden = false;
static int host_tz_offset_minutes = 0;

bool ude_platform_get_time_info(uint32_t *out_utc_epoch, bool *out_rtc_valid)
{
    time_t now = time(NULL);
    if (out_utc_epoch != NULL)
        *out_utc_epoch = now > 0 ? (uint32_t)now : 0U;
    if (out_rtc_valid != NULL)
        *out_rtc_valid = (now > 0);
    return now > 0;
}

int ude_platform_get_tz_offset(void)
{
    time_t now;
    struct tm local_time;

    if (host_tz_overridden)
        return host_tz_offset_minutes;

    now = time(NULL);
    if (now != (time_t)-1 && localtime_r(&now, &local_time) != NULL) {
        struct tm utc_time;
        if (gmtime_r(&now, &utc_time) != NULL) {
            time_t local_epoch = mktime(&local_time);
            time_t utc_epoch = mktime(&utc_time);
            if (local_epoch != (time_t)-1 && utc_epoch != (time_t)-1)
                return (int)(difftime(local_epoch, utc_epoch) / 60.0);
        }
    }

    return 0;
}

void ude_platform_set_tz_offset(int offset_minutes)
{
    host_tz_offset_minutes = offset_minutes;
    host_tz_overridden = true;
}

bool ude_platform_get_working_directory(char *path, size_t capacity)
{
    if (path == NULL || capacity == 0)
        return false;

    return getcwd(path, capacity) != NULL;
}

bool ude_platform_get_home_directory(char *path, size_t capacity)
{
    const char *home_directory;
    struct passwd *password_entry;

    if (path == NULL || capacity == 0)
        return false;

    home_directory = getenv("HOME");
    if (home_directory != NULL && home_directory[0] != '\0') {
        snprintf(path, capacity, "%s", home_directory);
        return true;
    }

    password_entry = getpwuid(getuid());
    if (password_entry == NULL || password_entry->pw_dir == NULL)
        return false;

    snprintf(path, capacity, "%s", password_entry->pw_dir);
    return true;
}

bool ude_platform_join_path(char *destination, size_t capacity, const char *directory,
                            const char *name)
{
    int required_length;

    if (destination == NULL || capacity == 0 || directory == NULL || name == NULL)
        return false;

    if (name[0] == '/') {
        required_length = snprintf(destination, capacity, "%s", name);
    } else if (strcmp(directory, "/") == 0) {
        required_length = snprintf(destination, capacity, "/%s", name);
    } else {
        size_t directory_length = strlen(directory);

        if (directory_length > 0 && directory[directory_length - 1] == '/')
            required_length = snprintf(destination, capacity, "%s%s", directory, name);
        else
            required_length = snprintf(destination, capacity, "%s/%s", directory, name);
    }

    if (required_length < 0 || (size_t)required_length >= capacity) {
        destination[0] = '\0';
        return false;
    }

    return true;
}

bool ude_platform_parent_path(const char *path, char *destination, size_t capacity)
{
    size_t path_length;
    size_t separator_position;

    if (path == NULL || destination == NULL || capacity == 0 || path[0] != '/')
        return false;

    path_length = strlen(path);
    while (path_length > 1 && path[path_length - 1] == '/')
        path_length--;

    if (path_length == 1 && path[0] == '/') {
        snprintf(destination, capacity, "/");
        return true;
    }

    separator_position = path_length;
    while (separator_position > 0 && path[separator_position - 1] != '/')
        separator_position--;

    if (separator_position <= 1) {
        snprintf(destination, capacity, "/");
        return true;
    }

    while (separator_position > 1 && path[separator_position - 2] == '/')
        separator_position--;

    if (separator_position - 1 >= capacity)
        return false;

    memcpy(destination, path, separator_position - 1);
    destination[separator_position - 1] = '\0';
    return true;
}

bool ude_platform_is_simple_name(const char *name)
{
    size_t length;

    if (name == NULL || name[0] == '\0')
        return false;

    if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
        return false;

    length = strlen(name);
    if (length >= UDE_PATH_CAPACITY)
        return false;

    for (size_t index = 0; index < length; index++) {
        if (name[index] == '/')
            return false;
    }

    return true;
}

int ude_platform_list_directory(const char *path, ude_directory_entry *entries, int capacity,
                                char *error, size_t error_capacity)
{
    DIR *directory;
    struct dirent *directory_entry;
    int entry_count = 0;

    if (path == NULL || entries == NULL || capacity <= 0)
        return -1;

    directory = opendir(path);
    if (directory == NULL) {
        ude_platform_set_errno_error(error, error_capacity, "open ", path);
        return -1;
    }

    while ((directory_entry = readdir(directory)) != NULL) {
        struct stat entry_status;
        ude_directory_entry *entry;
        char entry_path[UDE_PATH_CAPACITY];

        if (strcmp(directory_entry->d_name, ".") == 0 ||
            strcmp(directory_entry->d_name, "..") == 0)
            continue;

        if (entry_count >= capacity)
            break;

        if (!ude_platform_join_path(entry_path, sizeof(entry_path), path,
                                    directory_entry->d_name))
            continue;

        if (lstat(entry_path, &entry_status) != 0)
            continue;

        entry = &entries[entry_count];
        memset(entry, 0, sizeof(*entry));
        snprintf(entry->name, sizeof(entry->name), "%s", directory_entry->d_name);
        entry->inode = (uint32_t)entry_status.st_ino;
        entry->mode = (uint32_t)entry_status.st_mode;
        entry->size = entry_status.st_size > 0 ? (uint32_t)entry_status.st_size : 0;
        entry->is_directory = S_ISDIR(entry_status.st_mode);
        entry->is_regular = S_ISREG(entry_status.st_mode);
        entry->is_link = S_ISLNK(entry_status.st_mode);
        entry_count++;
    }

    if (closedir(directory) != 0 && entry_count == 0) {
        ude_platform_set_errno_error(error, error_capacity, "close ", path);
        return -1;
    }

    qsort(entries, (size_t)entry_count, sizeof(entries[0]), ude_platform_entry_compare);
    if (error != NULL && error_capacity > 0)
        error[0] = '\0';
    return entry_count;
}

bool ude_platform_get_path_information(const char *path, ude_path_information *information,
                                       char *error, size_t error_capacity)
{
    struct stat path_status;
    const char *name;

    if (path == NULL || information == NULL)
        return false;

    if (lstat(path, &path_status) != 0) {
        ude_platform_set_errno_error(error, error_capacity, "stat ", path);
        return false;
    }

    memset(information, 0, sizeof(*information));
    name = strrchr(path, '/');
    name = name != NULL ? name + 1 : path;
    snprintf(information->name, sizeof(information->name), "%s", name);
    information->inode = (uint32_t)path_status.st_ino;
    information->mode = (uint32_t)path_status.st_mode;
    information->size = path_status.st_size > 0 ? (uint32_t)path_status.st_size : 0;
    information->owner_identifier = (uint32_t)path_status.st_uid;
    information->is_directory = S_ISDIR(path_status.st_mode);
    information->is_regular = S_ISREG(path_status.st_mode);
    information->is_link = S_ISLNK(path_status.st_mode);
    if (error != NULL && error_capacity > 0)
        error[0] = '\0';
    return true;
}

bool ude_platform_create_directory(const char *path, char *error, size_t error_capacity)
{
    if (path == NULL) {
        ude_platform_set_error(error, error_capacity, "invalid directory path");
        return false;
    }

    if (mkdir(path, 0777) != 0) {
        ude_platform_set_errno_error(error, error_capacity, "mkdir ", path);
        return false;
    }

    if (error != NULL && error_capacity > 0)
        error[0] = '\0';
    return true;
}

bool ude_platform_remove_file(const char *path, char *error, size_t error_capacity)
{
    if (path == NULL) {
        ude_platform_set_error(error, error_capacity, "invalid file path");
        return false;
    }

    if (unlink(path) != 0) {
        ude_platform_set_errno_error(error, error_capacity, "unlink ", path);
        return false;
    }

    if (error != NULL && error_capacity > 0)
        error[0] = '\0';
    return true;
}

bool ude_platform_remove_directory(const char *path, char *error, size_t error_capacity)
{
    if (path == NULL) {
        ude_platform_set_error(error, error_capacity, "invalid directory path");
        return false;
    }

    if (rmdir(path) != 0) {
        ude_platform_set_errno_error(error, error_capacity, "rmdir ", path);
        return false;
    }

    if (error != NULL && error_capacity > 0)
        error[0] = '\0';
    return true;
}

bool ude_platform_rename_path(const char *from_path, const char *to_path, char *error,
                              size_t error_capacity)
{
    if (from_path == NULL || to_path == NULL) {
        ude_platform_set_error(error, error_capacity, "invalid rename path");
        return false;
    }

    if (rename(from_path, to_path) != 0) {
        ude_platform_set_errno_error(error, error_capacity, "rename ", from_path);
        return false;
    }

    if (error != NULL && error_capacity > 0)
        error[0] = '\0';
    return true;
}

bool ude_platform_copy_file(const char *from_path, const char *to_path, char *error,
                            size_t error_capacity)
{
    int input_descriptor;
    int output_descriptor;
    struct stat input_status;
    char buffer[4096];
    bool copied = false;

    if (from_path == NULL || to_path == NULL) {
        ude_platform_set_error(error, error_capacity, "invalid copy path");
        return false;
    }

    if (strcmp(from_path, to_path) == 0) {
        ude_platform_set_error(error, error_capacity, "source and destination are identical");
        return false;
    }

    input_descriptor = open(from_path, O_RDONLY);
    if (input_descriptor < 0) {
        ude_platform_set_errno_error(error, error_capacity, "open ", from_path);
        return false;
    }

    if (fstat(input_descriptor, &input_status) != 0 || !S_ISREG(input_status.st_mode)) {
        ude_platform_set_error(error, error_capacity, "source is not a regular file");
        close(input_descriptor);
        return false;
    }

    output_descriptor = open(to_path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (output_descriptor < 0) {
        ude_platform_set_errno_error(error, error_capacity, "create ", to_path);
        close(input_descriptor);
        return false;
    }

    for (;;) {
        ssize_t bytes_read = read(input_descriptor, buffer, sizeof(buffer));

        if (bytes_read < 0) {
            if (errno == EINTR)
                continue;
            ude_platform_set_errno_error(error, error_capacity, "read ", from_path);
            break;
        }

        if (bytes_read == 0) {
            copied = true;
            break;
        }

        ssize_t written_total = 0;
        while (written_total < bytes_read) {
            ssize_t bytes_written = write(output_descriptor, buffer + written_total,
                                          (size_t)(bytes_read - written_total));

            if (bytes_written < 0) {
                if (errno == EINTR)
                    continue;
                ude_platform_set_errno_error(error, error_capacity, "write ", to_path);
                break;
            }

            written_total += bytes_written;
        }

        if (written_total != bytes_read)
            break;
    }

    close(input_descriptor);
    if (close(output_descriptor) != 0 && copied) {
        ude_platform_set_errno_error(error, error_capacity, "close ", to_path);
        copied = false;
    }

    if (copied) {
        (void)chmod(to_path, input_status.st_mode & 07777);
        if (error != NULL && error_capacity > 0)
            error[0] = '\0';
    } else {
        unlink(to_path);
    }

    return copied;
}

bool ude_platform_spawn_shell(ude_process *process, const char *working_directory, char *error,
                              size_t error_capacity)
{
    int input_pipe[2] = {-1, -1};
    int output_pipe[2] = {-1, -1};
    pid_t child_identifier;

    if (process == NULL) {
        ude_platform_set_error(error, error_capacity, "invalid process handle");
        return false;
    }

    memset(process, 0, sizeof(*process));
    process->input_descriptor = -1;
    process->output_descriptor = -1;

    if (pipe(input_pipe) != 0 || pipe(output_pipe) != 0) {
        ude_platform_set_errno_error(error, error_capacity, "pipe", "");
        if (input_pipe[0] >= 0)
            close(input_pipe[0]);
        if (input_pipe[1] >= 0)
            close(input_pipe[1]);
        if (output_pipe[0] >= 0)
            close(output_pipe[0]);
        if (output_pipe[1] >= 0)
            close(output_pipe[1]);
        return false;
    }

    child_identifier = fork();
    if (child_identifier < 0) {
        ude_platform_set_errno_error(error, error_capacity, "fork", "");
        close(input_pipe[0]);
        close(input_pipe[1]);
        close(output_pipe[0]);
        close(output_pipe[1]);
        return false;
    }

    if (child_identifier == 0) {
        close(input_pipe[1]);
        close(output_pipe[0]);
        if (dup2(input_pipe[0], STDIN_FILENO) < 0 ||
            dup2(output_pipe[1], STDOUT_FILENO) < 0 ||
            dup2(output_pipe[1], STDERR_FILENO) < 0)
            _exit(126);
        close(input_pipe[0]);
        close(output_pipe[1]);

        if (working_directory != NULL && working_directory[0] != '\0')
            (void)chdir(working_directory);

        execl("/bin/sh", "sh", "-i", (char *)NULL);
        _exit(127);
    }

    close(input_pipe[0]);
    close(output_pipe[1]);
    process->identifier = (int)child_identifier;
    process->input_descriptor = input_pipe[1];
    process->output_descriptor = output_pipe[0];
    process->alive = true;
    process->exit_status = 0;

    int output_flags = fcntl(process->output_descriptor, F_GETFL, 0);
    if (output_flags >= 0)
        (void)fcntl(process->output_descriptor, F_SETFL, output_flags | O_NONBLOCK);

    if (error != NULL && error_capacity > 0)
        error[0] = '\0';
    return true;
}

bool ude_platform_process_alive(ude_process *process)
{
    int child_status = 0;
    pid_t wait_result;

    if (process == NULL || !process->alive || process->identifier <= 0)
        return false;

    wait_result = waitpid((pid_t)process->identifier, &child_status, WNOHANG);
    if (wait_result == 0)
        return true;

    process->alive = false;
    if (wait_result == process->identifier && WIFEXITED(child_status))
        process->exit_status = WEXITSTATUS(child_status);
    else if (wait_result == process->identifier && WIFSIGNALED(child_status))
        process->exit_status = 128 + WTERMSIG(child_status);
    return false;
}

int ude_platform_process_read(ude_process *process, char *buffer, size_t capacity)
{
    ssize_t bytes_read;

    if (process == NULL || buffer == NULL || capacity == 0 || !process->alive)
        return -1;

    bytes_read = read(process->output_descriptor, buffer, capacity);
    if (bytes_read > 0)
        return (int)bytes_read;

    if (bytes_read == 0) {
        (void)ude_platform_process_alive(process);
        return -1;
    }

    if (errno == EAGAIN || errno == EWOULDBLOCK)
        return 0;

    if (errno == EINTR)
        return 0;

    (void)ude_platform_process_alive(process);
    return -1;
}

int ude_platform_process_write(ude_process *process, const char *buffer, size_t length)
{
    size_t written_total = 0;

    if (process == NULL || buffer == NULL || !process->alive)
        return -1;

    while (written_total < length) {
        ssize_t bytes_written = write(process->input_descriptor, buffer + written_total,
                                      length - written_total);

        if (bytes_written < 0) {
            if (errno == EINTR)
                continue;
            if (errno == EPIPE) {
                process->alive = false;
                return -1;
            }
            return -1;
        }

        written_total += (size_t)bytes_written;
    }

    return (int)written_total;
}

void ude_platform_process_close(ude_process *process)
{
    int child_status = 0;

    if (process == NULL)
        return;

    if (process->input_descriptor >= 0) {
        close(process->input_descriptor);
        process->input_descriptor = -1;
    }

    if (process->output_descriptor >= 0) {
        close(process->output_descriptor);
        process->output_descriptor = -1;
    }

    if (process->alive && process->identifier > 0) {
        kill((pid_t)process->identifier, SIGTERM);
        if (waitpid((pid_t)process->identifier, &child_status, 0) == process->identifier) {
            if (WIFEXITED(child_status))
                process->exit_status = WEXITSTATUS(child_status);
            else if (WIFSIGNALED(child_status))
                process->exit_status = 128 + WTERMSIG(child_status);
        }
    }

    process->alive = false;
}

bool ude_platform_get_system_information(ude_system_information *information)
{
    struct utsname system_name;
    struct passwd *password_entry;
    long page_count;
    long page_size;

    if (information == NULL)
        return false;

    memset(information, 0, sizeof(*information));
    if (uname(&system_name) == 0) {
        snprintf(information->system_name, sizeof(information->system_name), "%.63s",
                 system_name.sysname);
        snprintf(information->release, sizeof(information->release), "%.63s",
                 system_name.release);
        snprintf(information->machine, sizeof(information->machine), "%.63s",
                 system_name.machine);
    } else {
        snprintf(information->system_name, sizeof(information->system_name), "unknown");
        snprintf(information->release, sizeof(information->release), "unknown");
        snprintf(information->machine, sizeof(information->machine), "unknown");
    }

    information->user_identifier = (uint32_t)getuid();
    password_entry = getpwuid(getuid());
    if (password_entry != NULL && password_entry->pw_name != NULL)
        snprintf(information->login_name, sizeof(information->login_name), "%s",
                 password_entry->pw_name);
    else
        snprintf(information->login_name, sizeof(information->login_name), "user");

    page_count = sysconf(_SC_PHYS_PAGES);
    page_size = sysconf(_SC_PAGE_SIZE);
    if (page_count > 0 && page_size > 0) {
        information->total_memory_bytes = (uint64_t)page_count * (uint64_t)page_size;
        information->detected_memory_bytes = information->total_memory_bytes;
        information->memory_stats_available = true;
    }

    return true;
}

bool ude_platform_read_file(const char *path, char *buffer, size_t capacity, size_t *out_length,
                            char *error, size_t error_capacity)
{
    int fd;
    size_t total = 0;
    ude_path_information info;
    char probe_error[UDE_ERROR_CAPACITY];

    if (path == NULL || buffer == NULL || capacity == 0) {
        ude_platform_set_error(error, error_capacity, "invalid read request");
        return false;
    }
    /* Avoid blocking on FIFOs, terminal devices or directories. */
    if (ude_platform_get_path_information(path, &info, probe_error, sizeof(probe_error)) &&
        (info.is_directory || (!info.is_regular && !info.is_link))) {
        ude_platform_set_error(error, error_capacity,
                               info.is_directory ? "is a directory" : "not a regular file");
        return false;
    }
    fd = open(path, O_RDONLY);
    if (fd < 0) {
        ude_platform_set_errno_error(error, error_capacity, "open ", path);
        return false;
    }
    while (total + 1 < capacity) {
        ssize_t nread = read(fd, buffer + total, capacity - 1 - total);
        if (nread < 0) {
            ude_platform_set_errno_error(error, error_capacity, "read ", path);
            close(fd);
            return false;
        }
        if (nread == 0)
            break;
        total += (size_t)nread;
    }
    buffer[total] = '\0';
    close(fd);
    if (out_length != NULL)
        *out_length = total;
    if (error != NULL && error_capacity > 0)
        error[0] = '\0';
    return true;
}

bool ude_platform_write_file(const char *path, const char *data, size_t length, char *error,
                             size_t error_capacity)
{
    int fd;
    size_t offset = 0;

    if (path == NULL || (data == NULL && length > 0)) {
        ude_platform_set_error(error, error_capacity, "invalid write request");
        return false;
    }
    fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) {
        ude_platform_set_errno_error(error, error_capacity, "open ", path);
        return false;
    }
    while (offset < length) {
        ssize_t written = write(fd, data + offset, length - offset);
        if (written <= 0) {
            ude_platform_set_errno_error(error, error_capacity, "write ", path);
            close(fd);
            return false;
        }
        offset += (size_t)written;
    }
    close(fd);
    if (error != NULL && error_capacity > 0)
        error[0] = '\0';
    return true;
}
