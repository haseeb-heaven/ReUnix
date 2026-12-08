/* ReUnix project code; not part of original AT&T Bell Labs Unix V7.
 * Minimal libc compatibility for Microwindows on the V7 userland.
 * Nothing here claims full POSIX support. */
#include <errno.h>
#include <fcntl.h>
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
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
    if (strlen(current_directory) + 1 > size) {
        errno = EINVAL;
        return NULL;
    }
    strcpy(buffer, current_directory);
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
