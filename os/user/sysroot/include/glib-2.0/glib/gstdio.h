/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_GSTDIO_H
#define _TRUEUNIX_GSTDIO_H

#include <glib.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>

int g_access(const gchar *filename, int mode);
int g_chmod(const gchar *filename, int mode);
int g_open(const gchar *filename, int flags, int mode);
int g_rename(const gchar *oldname, const gchar *newname);
int g_mkdir(const gchar *dirname, int mode);
int g_stat(const gchar *filename, struct stat *buf);
int g_unlink(const gchar *filename);
int g_remove(const gchar *filename);
int g_rmdir(const gchar *dirname);
FILE *g_fopen(const gchar *filename, const gchar *mode);
int g_mkstemp(gchar *tmpl);
int g_mkdir_with_parents(const gchar *pathname, int mode);

#endif
