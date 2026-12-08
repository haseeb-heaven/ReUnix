/* ReUnix project code; not part of original AT&T Bell Labs Unix V7.
 * Minimal libc compatibility for Microwindows on the V7 userland.
 * Nothing here claims full POSIX support. */
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <stddef.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/mman.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#include <v7_sys.h>

int errno;

extern char **environ;

static char current_directory[1024] = "/";

char *getenv(const char *name)
{
    size_t length;
    char **entry;

    if (name == NULL || environ == NULL)
        return NULL;
    length = strlen(name);
    for (entry = environ; *entry != NULL; entry++) {
        if (strncmp(*entry, name, length) == 0 && (*entry)[length] == '=')
            return *entry + length + 1;
    }
    return NULL;
}

int open(const char *path, int flags, ...)
{
    if ((flags & O_CREAT) != 0) {
        int mode;
        va_list args;
        va_start(args, flags);
        mode = va_arg(args, int);
        va_end(args);
        return v7_creat(path, mode);
    }
    return v7_open(path, flags & O_ACCMODE);
}

int close(int fd) { return v7_close(fd); }
int read(int fd, void *buffer, unsigned int count) { return v7_read(fd, buffer, count); }
int write(int fd, const void *buffer, unsigned int count) { return v7_write(fd, buffer, count); }
long lseek(int fd, long offset, int whence) { return (long)v7_lseek(fd, (int32_t)offset, whence); }
int unlink(const char *path) { return v7_unlink(path); }
int getpid(void) { return v7_getpid(); }

int chdir(const char *path)
{
    if (v7_chdir(path) < 0)
        return -1;
    snprintf(current_directory, sizeof(current_directory), "%s", path);
    return 0;
}

char *getcwd(char *buffer, size_t size)
{
    if (buffer == NULL || size == 0)
        return NULL;
    {
        size_t length = strlen(current_directory) + 1;
        if (length > size) {
            errno = EINVAL;
            return NULL;
        }
        memcpy(buffer, current_directory, length);
    }
    return buffer;
}

int stat(const char *path, struct stat *buffer)
{
    struct v7_stat info;

    if (buffer == NULL)
        return -1;
    if (v7_stat(path, &info) < 0)
        return -1;
    memcpy(buffer, &info, sizeof(info));
    return 0;
}

int fstat(int fd, struct stat *buffer)
{
    struct v7_stat info;

    if (buffer == NULL)
        return -1;
    if (v7_fstat(fd, &info) < 0)
        return -1;
    memcpy(buffer, &info, sizeof(info));
    return 0;
}

int isatty(int fd)
{
    (void)fd;
    return 0;
}

unsigned int sleep(unsigned int seconds)
{
    int32_t start = v7_time(NULL);

    while (seconds > 0) {
        int32_t now = v7_time(NULL);
        if (now - start >= (int32_t)seconds)
            break;
    }
    return 0;
}

int usleep(unsigned long microseconds)
{
    (void)microseconds;
    errno = ENOSYS;
    return -1;
}

time_t time(time_t *out)
{
    int32_t value = v7_time(NULL);
    if (out != NULL)
        *out = (time_t)value;
    return (time_t)value;
}

int gettimeofday(struct timeval *tv, struct timezone *tz)
{
    if (tv != NULL) {
        tv->tv_sec = (long)v7_time(NULL);
        tv->tv_usec = 0;
    }
    if (tz != NULL) {
        tz->tz_minuteswest = 0;
        tz->tz_dsttime = 0;
    }
    return 0;
}

struct tm *localtime(const time_t *value)
{
    static struct tm result;
    static const int month_days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    long seconds = value != NULL ? (long)*value : (long)v7_time(NULL);
    long days = seconds / 86400L;
    long remainder = seconds % 86400L;
    int year = 1970;
    int month;

    result.tm_hour = (int)(remainder / 3600L);
    remainder %= 3600L;
    result.tm_min = (int)(remainder / 60L);
    result.tm_sec = (int)(remainder % 60L);
    result.tm_wday = (int)((days + 4) % 7);
    result.tm_isdst = 0;
    for (;;) {
        int year_days = (year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) ? 366 : 365;
        if (days < year_days)
            break;
        days -= year_days;
        year++;
    }
    for (month = 0; month < 12; month++) {
        int days_in_month = month_days[month] +
                            ((month == 1 && (year % 4 == 0 &&
                                             (year % 100 != 0 || year % 400 == 0))) ? 1 : 0);
        if (days < days_in_month)
            break;
        days -= days_in_month;
    }
    result.tm_year = year - 1900;
    result.tm_mon = month;
    result.tm_mday = (int)days + 1;
    result.tm_yday = 0;
    return &result;
}

int strcasecmp(const char *left, const char *right)
{
    while (*left != '\0' && *right != '\0') {
        int a = (unsigned char)*left;
        int b = (unsigned char)*right;
        if (a >= 'A' && a <= 'Z') a += 32;
        if (b >= 'A' && b <= 'Z') b += 32;
        if (a != b)
            return a - b;
        left++;
        right++;
    }
    return (unsigned char)*left - (unsigned char)*right;
}

int strncasecmp(const char *left, const char *right, size_t count)
{
    while (count > 0 && *left != '\0' && *right != '\0') {
        int a = (unsigned char)*left;
        int b = (unsigned char)*right;
        if (a >= 'A' && a <= 'Z') a += 32;
        if (b >= 'A' && b <= 'Z') b += 32;
        if (a != b)
            return a - b;
        left++;
        right++;
        count--;
    }
    if (count == 0)
        return 0;
    return (unsigned char)*left - (unsigned char)*right;
}

double sqrt(double value)
{
    double guess;

    if (value <= 0.0)
        return 0.0;
    guess = value > 1.0 ? value / 2.0 : 1.0;
    for (int i = 0; i < 24; i++)
        guess = (guess + value / guess) / 2.0;
    return guess;
}

double fabs(double value)
{
    return value < 0.0 ? -value : value;
}

double floor(double value)
{
    long truncated = (long)value;
    if (value < 0.0 && (double)truncated != value)
        truncated--;
    return (double)truncated;
}

sighandler_t signal(int number, sighandler_t handler)
{
    (void)number;
    (void)handler;
    errno = ENOSYS;
    return SIG_DFL;
}

int sprintf(char *buffer, const char *format, ...)
{
    va_list args;
    int result;

    va_start(args, format);
    result = vsnprintf(buffer, 4096, format, args);
    va_end(args);
    return result;
}

int sscanf(const char *text, const char *format, ...)
{
    va_list args;
    const char *input = text;
    int assigned = 0;

    va_start(args, format);
    while (*format != '\0') {
        if (*format == ' ' || *format == '\t') {
            while (*input == ' ' || *input == '\t')
                input++;
            format++;
            continue;
        }
        if (*format != '%') {
            if (*input != *format)
                break;
            input++;
            format++;
            continue;
        }
        format++;
        {
            int width = 0;
            char conversion;
            while (*format >= '0' && *format <= '9') {
                width = width * 10 + (*format - '0');
                format++;
            }
            conversion = *format;
            while (*input == ' ')
                input++;
            if (conversion == 'd' || conversion == 'u') {
                int sign = 1;
                long value = 0;
                int digits = 0;
                if (conversion == 'd' && (*input == '-' || *input == '+')) {
                    if (*input == '-')
                        sign = -1;
                    input++;
                }
                while (*input >= '0' && *input <= '9' && (width == 0 || digits < width)) {
                    value = value * 10 + (*input - '0');
                    input++;
                    digits++;
                }
                if (digits == 0)
                    break;
                *va_arg(args, int *) = (int)(sign * value);
                assigned++;
            } else if (conversion == 'x') {
                unsigned long value = 0;
                int digits = 0;
                while ((width == 0 || digits < width)) {
                    int digit;
                    if (*input >= '0' && *input <= '9') digit = *input - '0';
                    else if (*input >= 'a' && *input <= 'f') digit = *input - 'a' + 10;
                    else if (*input >= 'A' && *input <= 'F') digit = *input - 'A' + 10;
                    else break;
                    value = value * 16 + (unsigned long)digit;
                    input++;
                    digits++;
                }
                if (digits == 0)
                    break;
                *va_arg(args, unsigned int *) = (unsigned int)value;
                assigned++;
            } else if (conversion == 's') {
                char *out = va_arg(args, char *);
                int count = 0;
                while (*input != '\0' && *input != ' ' && *input != '\t' &&
                       (width == 0 || count < width)) {
                    out[count++] = *input++;
                }
                out[count] = '\0';
                if (count == 0)
                    break;
                assigned++;
            } else if (conversion == 'c') {
                char *out = va_arg(args, char *);
                if (*input == '\0')
                    break;
                *out = *input++;
                assigned++;
            } else {
                break;
            }
        }
        format++;
    }
    va_end(args);
    return assigned;
}

int access(const char *path, int mode)
{
    struct v7_stat info;

    if (v7_stat(path, &info) < 0)
        return -1;
    if (mode == F_OK)
        return 0;
    if ((mode & R_OK) != 0 && (info.st_mode & 0444) == 0)
        return -1;
    if ((mode & W_OK) != 0 && (info.st_mode & 0222) == 0)
        return -1;
    if ((mode & X_OK) != 0 && (info.st_mode & 0111) == 0)
        return -1;
    return 0;
}

void *mmap(void *address, size_t length, int protection, int flags, int fd, off_t offset)
{
    void *memory;

    (void)address;
    (void)protection;
    (void)flags;
    memory = malloc(length);
    if (memory == NULL) {
        errno = ENOMEM;
        return MAP_FAILED;
    }
    if (fd >= 0) {
        if (lseek(fd, offset, 0) < 0 || read(fd, memory, length) < 0) {
            free(memory);
            return MAP_FAILED;
        }
    }
    return memory;
}

int munmap(void *address, size_t length)
{
    (void)length;
    free(address);
    return 0;
}

long strtol(const char *text, char **end, int base)
{
    const char *cursor = text;
    unsigned long value = 0;
    int sign = 1;
    int digits = 0;
    int radix = base;

    while (*cursor == ' ' || *cursor == '\t' || *cursor == '\n')
        cursor++;
    if (*cursor == '-' || *cursor == '+') {
        if (*cursor == '-')
            sign = -1;
        cursor++;
    }
    if (radix == 0) {
        if (cursor[0] == '0' && (cursor[1] == 'x' || cursor[1] == 'X')) {
            radix = 16;
            cursor += 2;
        } else if (cursor[0] == '0') {
            radix = 8;
        } else {
            radix = 10;
        }
    } else if (radix == 16 && cursor[0] == '0' && (cursor[1] == 'x' || cursor[1] == 'X')) {
        cursor += 2;
    }
    for (;;) {
        int digit;
        if (*cursor >= '0' && *cursor <= '9') digit = *cursor - '0';
        else if (*cursor >= 'a' && *cursor <= 'z') digit = *cursor - 'a' + 10;
        else if (*cursor >= 'A' && *cursor <= 'Z') digit = *cursor - 'A' + 10;
        else break;
        if (digit >= radix) break;
        value = value * (unsigned long)radix + (unsigned long)digit;
        cursor++;
        digits++;
    }
    if (end != NULL)
        *end = (char *)(digits > 0 ? cursor : text);
    return sign > 0 ? (long)value : -(long)value;
}

int vsprintf(char *buffer, const char *format, va_list args)
{
    return vsnprintf(buffer, 4096, format, args);
}

int select(int nfds, fd_set *readfds, fd_set *writefds, fd_set *exceptfds,
           struct timeval *timeout)
{
    /* UDE injects input directly; no file descriptors are ever ready here. */
    (void)nfds;
    (void)readfds;
    (void)writefds;
    (void)exceptfds;
    (void)timeout;
    return 0;
}

void _exit(int status)
{
    v7_exit(status);
}

char *strdup(const char *text)
{
    size_t length;
    char *copy;

    if (text == NULL)
        return NULL;
    length = strlen(text) + 1;
    copy = malloc(length);
    if (copy != NULL)
        memcpy(copy, text, length);
    return copy;
}

static double wrap_angle(double value)
{
    const double pi = 3.141592653589793;
    const double two_pi = 6.283185307179586;

    while (value > pi)
        value -= two_pi;
    while (value < -pi)
        value += two_pi;
    return value;
}

double sin(double value)
{
    double term;
    double sum;
    double square;

    value = wrap_angle(value);
    term = value;
    sum = value;
    square = value * value;
    for (int step = 1; step < 10; step++) {
        term *= -square / (double)((2 * step) * (2 * step + 1));
        sum += term;
    }
    return sum;
}

double cos(double value)
{
    return sin(value + 1.5707963267948966);
}

double atan(double value)
{
    int invert = 0;
    int negate = 0;
    double result = 0.0;
    double term;
    double square;

    if (value < 0.0) {
        value = -value;
        negate = 1;
    }
    if (value > 1.0) {
        value = 1.0 / value;
        invert = 1;
    }
    term = value;
    square = value * value;
    for (int step = 0; step < 40; step++) {
        double add = term / (double)(2 * step + 1);
        result += (step % 2 == 0) ? add : -add;
        term *= square;
        if (term < 1e-12 && term > -1e-12)
            break;
    }
    if (invert)
        result = 1.5707963267948966 - result;
    return negate ? -result : result;
}

unsigned long strtoul(const char *text, char **end, int base)
{
    const char *cursor = text;
    unsigned long value = 0;
    int digits = 0;
    int radix = base;
    int negative = 0;

    while (*cursor == ' ' || *cursor == '\t' || *cursor == '\n')
        cursor++;
    if (*cursor == '-' || *cursor == '+') {
        negative = *cursor == '-';
        cursor++;
    }
    if (radix == 0) {
        if (cursor[0] == '0' && (cursor[1] == 'x' || cursor[1] == 'X')) {
            radix = 16;
            cursor += 2;
        } else if (cursor[0] == '0') {
            radix = 8;
        } else {
            radix = 10;
        }
    } else if (radix == 16 && cursor[0] == '0' && (cursor[1] == 'x' || cursor[1] == 'X')) {
        cursor += 2;
    }
    for (;;) {
        int digit;
        if (*cursor >= '0' && *cursor <= '9') digit = *cursor - '0';
        else if (*cursor >= 'a' && *cursor <= 'z') digit = *cursor - 'a' + 10;
        else if (*cursor >= 'A' && *cursor <= 'Z') digit = *cursor - 'A' + 10;
        else break;
        if (digit >= radix) break;
        value = value * (unsigned long)radix + (unsigned long)digit;
        cursor++;
        digits++;
    }
    if (end != NULL)
        *end = (char *)(digits > 0 ? cursor : text);
    return negative ? (unsigned long)(-(long)value) : value;
}

struct v7_direct_entry {
    unsigned short d_ino;
    char d_name[14];
};

DIR *opendir(const char *path)
{
    int fd = v7_open(path, V7_O_RDONLY);
    DIR *directory;

    if (fd < 0)
        return NULL;
    directory = malloc(sizeof(DIR));
    if (directory == NULL) {
        v7_close(fd);
        return NULL;
    }
    directory->fd = fd;
    snprintf(directory->path, sizeof(directory->path), "%s", path);
    directory->entry.d_name[0] = '\0';
    return directory;
}

dirent *readdir(DIR *directory)
{
    struct v7_direct_entry raw;

    if (directory == NULL)
        return NULL;
    while (v7_read(directory->fd, &raw, sizeof(raw)) == (int)sizeof(raw)) {
        int length = 0;
        if (raw.d_ino == 0)
            continue;
        while (length < 14 && raw.d_name[length] != '\0')
            length++;
        memcpy(directory->entry.d_name, raw.d_name, (size_t)length);
        directory->entry.d_name[length] = '\0';
        directory->entry.d_ino = raw.d_ino;
        {
            char full_path[1024];
            struct v7_stat info;
            snprintf(full_path, sizeof(full_path), "%s/%s", directory->path,
                     directory->entry.d_name);
            directory->entry.d_type = DT_UNKNOWN;
            if (v7_stat(full_path, &info) == 0) {
                if ((info.st_mode & S_IFMT) == S_IFDIR)
                    directory->entry.d_type = DT_DIR;
                else if ((info.st_mode & S_IFMT) == S_IFREG)
                    directory->entry.d_type = DT_REG;
            }
        }
        return &directory->entry;
    }
    return NULL;
}

int closedir(DIR *directory)
{
    if (directory == NULL)
        return -1;
    v7_close(directory->fd);
    free(directory);
    return 0;
}

int alphasort(const dirent **left, const dirent **right)
{
    return strcmp((*left)->d_name, (*right)->d_name);
}

int scandir(const char *path, dirent ***name_list,
            int (*filter)(const dirent *entry),
            int (*compare)(const dirent **left, const dirent **right))
{
    DIR *directory = opendir(path);
    dirent **list = NULL;
    int count = 0;
    int capacity = 0;
    dirent *entry;

    if (directory == NULL)
        return -1;
    while ((entry = readdir(directory)) != NULL) {
        dirent *copy;
        if (filter != NULL && !filter(entry))
            continue;
        if (count == capacity) {
            int next_capacity = capacity == 0 ? 16 : capacity * 2;
            dirent **next = realloc(list, (size_t)next_capacity * sizeof(dirent *));
            if (next == NULL)
                break;
            list = next;
            capacity = next_capacity;
        }
        copy = malloc(sizeof(dirent));
        if (copy == NULL)
            break;
        *copy = *entry;
        list[count++] = copy;
    }
    closedir(directory);
    if (compare != NULL && count > 1)
        qsort(list, (size_t)count, sizeof(dirent *),
              (int (*)(const void *, const void *))compare);
    *name_list = list;
    return count;
}
