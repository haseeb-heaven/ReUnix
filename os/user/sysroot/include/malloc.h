/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_MALLOC_H
#define _TRUEUNIX_MALLOC_H

#include <stdlib.h>
#include <stddef.h>
#include <sys/types.h>

void *memalign(size_t alignment, size_t size);
void *valloc(size_t size);
size_t malloc_usable_size(void *pointer);

#endif
