/* ReUnix project code; not part of original Research Unix V7. */

#ifndef REUNIX_USER_STDLIB_H
#define REUNIX_USER_STDLIB_H

#include <stddef.h>

void *malloc(size_t size);
void *calloc(size_t count, size_t size);
void *realloc(void *pointer, size_t size);
void free(void *pointer);
void exit(int status);
void qsort(void *base, size_t count, size_t element_size,
           int (*compare)(const void *, const void *));
int atoi(const char *string);
char *getenv(const char *name);


long strtol(const char *text, char **end, int base);
unsigned long strtoul(const char *text, char **end, int base);
int abs(int value);
#endif
