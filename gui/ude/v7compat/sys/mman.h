/* ReUnix V7 compatibility header for Microwindows.
 * Private read-only mappings are emulated with malloc + read. */
#ifndef V7COMPAT_SYS_MMAN_H
#define V7COMPAT_SYS_MMAN_H

#include <stddef.h>
#include <sys/types.h>

#define PROT_NONE 0
#define PROT_READ 1
#define PROT_WRITE 2
#define MAP_SHARED 1
#define MAP_PRIVATE 2
#define MAP_FIXED 0x10
#define MAP_FAILED ((void *)-1)

void *mmap(void *address, size_t length, int protection, int flags, int fd, off_t offset);
int munmap(void *address, size_t length);

#endif
