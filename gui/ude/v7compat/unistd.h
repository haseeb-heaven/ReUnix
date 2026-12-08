/* ReUnix V7 compatibility header for Microwindows. */
#ifndef V7COMPAT_UNISTD_H
#define V7COMPAT_UNISTD_H

#include <stddef.h>
#include <sys/types.h>
#include <v7_sys.h>

#define STDIN_FILENO 0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2
#define F_OK 0
#define X_OK 1
#define W_OK 2
#define R_OK 4
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

int close(int fd);
int read(int fd, void *buffer, unsigned int count);
int write(int fd, const void *buffer, unsigned int count);
int open(const char *path, int flags, ...);
long lseek(int fd, long offset, int whence);
int unlink(const char *path);
int chdir(const char *path);
int getpid(void);
unsigned int sleep(unsigned int seconds);
int usleep(unsigned long microseconds);
int isatty(int fd);
char *getenv(const char *name);
char *getcwd(char *buffer, size_t size);
int access(const char *path, int mode);
void _exit(int status);

#endif
