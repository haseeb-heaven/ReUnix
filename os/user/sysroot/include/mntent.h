/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_MNTENT_H
#define _TRUEUNIX_MNTENT_H

#include <stdio.h>

#define MOUNTED "/etc/mtab"

struct mntent {
    char *mnt_fsname;
    char *mnt_dir;
    char *mnt_type;
    char *mnt_opts;
    int mnt_freq;
    int mnt_passno;
};

FILE *setmntent(const char *filename, const char *type);
struct mntent *getmntent(FILE *stream);
int endmntent(FILE *stream);
char *hasmntopt(const struct mntent *entry, const char *option);

#define MNTOPT_DEFAULTS "defaults"
#define MNTOPT_RO "ro"
#define MNTOPT_RW "rw"
#define MNTOPT_SUID "suid"
#define MNTOPT_NOSUID "nosuid"
#define MNTOPT_NOAUTO "noauto"
#define MNTOPT_NODEV "nodev"
#define MNTOPT_DEV "dev"
#define MNTOPT_NOEXEC "noexec"
#define MNTOPT_EXEC "exec"
#define MNTOPT_NOSYMFOLLOW "nosymfollow"
#define MNTOPT_SYMFOLLOW "symfollow"
#define MNTOPT_NOUSER "nouser"
#define MNTOPT_USER "user"
#define MNTOPT_OWNER "owner"
#define MNTOPT_GROUP "group"
#define MNTOPT_RELATIME "relatime"
#define MNTOPT_NORELATIME "norelatime"
#endif
