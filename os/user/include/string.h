/* ReUnix project code; not part of original Research Unix V7. */

#ifndef REUNIX_USER_STRING_H
#define REUNIX_USER_STRING_H

#include <stddef.h>

void *memcpy(void *destination, const void *source, size_t count);
void *memmove(void *destination, const void *source, size_t count);
void *memset(void *destination, int value, size_t count);
int memcmp(const void *left, const void *right, size_t count);

size_t strlen(const char *string);
size_t strnlen(const char *string, size_t max_len);
int strcmp(const char *left, const char *right);
int strncmp(const char *left, const char *right, size_t count);
char *strcpy(char *destination, const char *source);
char *strncpy(char *destination, const char *source, size_t count);
char *strcat(char *destination, const char *source);
char *strncat(char *destination, const char *source, size_t count);
char *strchr(const char *string, int ch);
char *strrchr(const char *string, int ch);
char *strstr(const char *haystack, const char *needle);


char *strdup(const char *text);
#endif
