/* ReUnix project code; not part of original Research Unix V7. */
#ifndef REUNIX_V7_DL_H
#define REUNIX_V7_DL_H

void *v7_dlopen(const char *path);
void *v7_dlsym(void *handle, const char *name);
int v7_dlclose(void *handle);

#endif
