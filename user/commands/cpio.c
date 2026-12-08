/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of cpio(1) (portable 070707 ASCII format). */

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__STDC_HOSTED__) && __STDC_HOSTED__ == 0
#include <v7_sys.h>
#else
#include <sys/stat.h>
#endif

static unsigned long parse_octal(const char *s, size_t n)
{
    unsigned long v = 0;
    for (size_t i = 0; i < n; i++) {
        if (s[i] >= '0' && s[i] <= '7') {
            v = (v << 3) | (unsigned long)(s[i] - '0');
        }
    }
    return v;
}

static bool get_file_meta(const char *path, unsigned long *mode_out, unsigned long *size_out)
{
#if defined(__STDC_HOSTED__) && __STDC_HOSTED__ == 0
    struct v7_stat st;
    if (v7_stat(path, &st) < 0) {
        return false;
    }
    *mode_out = (unsigned long)st.st_mode;
    *size_out = (unsigned long)st.st_size;
    return true;
#else
    struct stat st;
    if (stat(path, &st) < 0) {
        return false;
    }
    *mode_out = (unsigned long)st.st_mode;
    *size_out = (unsigned long)st.st_size;
    return true;
#endif
}

static int cpio_out(bool verbose)
{
    char path[512];
    char hdr[80];
    unsigned long ino = 1;
    char buf[4096];

    while (fgets(path, (int)sizeof(path), stdin) != NULL) {
        size_t plen = strlen(path);
        unsigned long mode = 0100644;
        unsigned long size = 0;
        FILE *fp;

        if (plen > 0 && path[plen - 1U] == '\n') {
            path[--plen] = '\0';
        }
        if (plen == 0) {
            continue;
        }
        if (!get_file_meta(path, &mode, &size)) {
            fprintf(stderr, "cpio: cannot stat %s\n", path);
            continue;
        }
        fp = fopen(path, "rb");
        if (fp == NULL) {
            fprintf(stderr, "cpio: cannot open %s\n", path);
            continue;
        }
        snprintf(hdr, sizeof(hdr),
                 "070707%06lo%06lo%06lo%06lo%06lo%06lo%06lo%011lo%06lo%011lo",
                 1UL, ino++, mode & 0777777UL, 0UL, 0UL, 1UL, 0UL, 0UL,
                 (unsigned long)(plen + 1U), size);
        fwrite(hdr, 1, 76, stdout);
        fwrite(path, 1, plen + 1U, stdout);
        {
            unsigned long rem = size;
            while (rem > 0) {
                size_t chunk = rem < sizeof(buf) ? (size_t)rem : sizeof(buf);
                size_t got = fread(buf, 1, chunk, fp);
                if (got == 0) {
                    break;
                }
                fwrite(buf, 1, got, stdout);
                rem -= (unsigned long)got;
            }
        }
        fclose(fp);
        if (verbose) {
            fprintf(stderr, "%s\n", path);
        }
    }

    snprintf(hdr, sizeof(hdr),
             "070707%06lo%06lo%06lo%06lo%06lo%06lo%06lo%011lo%06lo%011lo",
             0UL, 0UL, 0UL, 0UL, 0UL, 1UL, 0UL, 0UL, 11UL, 0UL);
    fwrite(hdr, 1, 76, stdout);
    fwrite("TRAILER!!!", 1, 11, stdout);
    return 0;
}

static int cpio_in(bool list_only, bool verbose)
{
    char hdr[76];
    char name[512];
    char buf[4096];

    while (fread(hdr, 1, 76, stdin) == 76) {
        unsigned long namesize;
        unsigned long filesize;
        FILE *out = NULL;

        if (strncmp(hdr, "070707", 6) != 0) {
            fprintf(stderr, "cpio: invalid header magic\n");
            return 1;
        }
        namesize = parse_octal(hdr + 59, 6);
        filesize = parse_octal(hdr + 65, 11);
        if (namesize == 0 || namesize >= sizeof(name)) {
            fprintf(stderr, "cpio: invalid namesize\n");
            return 1;
        }
        if (fread(name, 1, (size_t)namesize, stdin) != (size_t)namesize) {
            fprintf(stderr, "cpio: unexpected EOF in name\n");
            return 1;
        }
        name[namesize - 1U] = '\0';
        if (strcmp(name, "TRAILER!!!") == 0) {
            break;
        }
        if (list_only) {
            puts(name);
        } else {
            out = fopen(name, "wb");
            if (out == NULL) {
                fprintf(stderr, "cpio: cannot create %s\n", name);
            } else if (verbose) {
                fprintf(stderr, "%s\n", name);
            }
        }
        {
            unsigned long rem = filesize;
            while (rem > 0) {
                size_t chunk = rem < sizeof(buf) ? (size_t)rem : sizeof(buf);
                size_t got = fread(buf, 1, chunk, stdin);
                if (got == 0) {
                    if (out != NULL) {
                        fclose(out);
                    }
                    fprintf(stderr, "cpio: unexpected EOF in file data\n");
                    return 1;
                }
                if (out != NULL) {
                    fwrite(buf, 1, got, out);
                }
                rem -= (unsigned long)got;
            }
        }
        if (out != NULL) {
            fclose(out);
        }
    }
    return 0;
}

int main(int argc, char **argv)
{
    bool mode_out = false;
    bool mode_in = false;
    bool list_only = false;
    bool verbose = false;

    for (int i = 1; i < argc; i++) {
        if (argv[i][0] != '-') {
            continue;
        }
        for (int j = 1; argv[i][j] != '\0'; j++) {
            char f = argv[i][j];
            if (f == 'o') {
                mode_out = true;
            } else if (f == 'i') {
                mode_in = true;
            } else if (f == 't') {
                list_only = true;
            } else if (f == 'v') {
                verbose = true;
            } else if (f == 'c') {
                /* Portable ASCII header is always used. */
            }
        }
    }

    if (mode_out && !mode_in) {
        return cpio_out(verbose);
    }
    if (mode_in) {
        return cpio_in(list_only, verbose);
    }
    fprintf(stderr, "usage: cpio -o|-i[t][v][c]\n");
    return 1;
}
