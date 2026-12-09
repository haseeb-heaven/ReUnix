/* ReUnix project code; not part of original Research Unix V7. */

#ifndef MW_TAR_H
#define MW_TAR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MW_TAR_BLOCK_SIZE 512U
#define MW_TAR_NAME_MAX 100
#define MW_TAR_MAX_ENTRIES 64

typedef struct mw_tar_entry {
    char name[MW_TAR_NAME_MAX];
    uint32_t mode;
    uint32_t size;
    bool is_dir;
    size_t data_offset;
} mw_tar_entry;

/* Parse a POSIX/V7 tar buffer in memory.  Returns entry count or -1 on error. */
int mw_tar_parse(const unsigned char *buf, size_t buf_len,
                 mw_tar_entry *entries, int max_entries);

/* Append a file or directory header + payload to a tar buffer.
 * Returns new used byte length, or -1 if capacity is exceeded. */
int mw_tar_append(unsigned char *buf, size_t capacity, size_t used,
                  const char *name, uint32_t mode, bool is_dir,
                  const unsigned char *data, size_t data_len);

/* Write the two zeroed 512-byte EOF blocks.  Returns new used length or -1. */
int mw_tar_finish(unsigned char *buf, size_t capacity, size_t used);

#endif
