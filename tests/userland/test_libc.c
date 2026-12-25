/* ReUnix project code; not part of original Research Unix V7. */
/* Guest test for os/user v7_libc: startup, strings, malloc, stdio, errno. */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <v7_sys.h>

static int failures = 0;

static void check(int condition, const char *name)
{
    if (condition) {
        printf("LIBC_PASS %s\n", name);
    } else {
        printf("LIBC_FAIL %s\n", name);
        failures++;
    }
}

static void test_strings(void)
{
    char buf[64];
    char overlap[16];

    check(strlen("hello") == 5, "strlen");
    check(strcmp("abc", "abd") < 0, "strcmp");
    check(strncmp("abcdef", "abcxyz", 3) == 0, "strncmp");
    strcpy(buf, "hello");
    strcat(buf, " world");
    check(strcmp(buf, "hello world") == 0, "strcpy-strcat");
    check(strchr(buf, 'w') == buf + 6, "strchr");
    check(strrchr(buf, 'l') == buf + 9, "strrchr");
    check(strstr(buf, "world") == buf + 6, "strstr");
    memcpy(overlap, "abcdefgh", 9);
    memmove(overlap + 2, overlap, 4);
    check(memcmp(overlap, "ababcdgh", 8) == 0, "memmove");
    memset(overlap, 'x', 4);
    check(memcmp(overlap, "xxxxcdgh", 8) == 0, "memset");
}

static void test_malloc(void)
{
    unsigned char *block;
    unsigned char *grown;
    unsigned char *zeroed;
    int ok = 1;

    block = (unsigned char *)malloc(1000);
    if (block == NULL) {
        check(0, "malloc");
        return;
    }
    for (int i = 0; i < 1000; i++) {
        block[i] = (unsigned char)(i & 0xff);
    }
    grown = (unsigned char *)realloc(block, 4000);
    if (grown == NULL) {
        check(0, "realloc");
        return;
    }
    for (int i = 0; i < 1000; i++) {
        if (grown[i] != (unsigned char)(i & 0xff)) {
            ok = 0;
        }
    }
    free(grown);
    zeroed = (unsigned char *)calloc(256, 1);
    if (zeroed == NULL) {
        check(0, "calloc");
        return;
    }
    for (int i = 0; i < 256; i++) {
        if (zeroed[i] != 0) {
            ok = 0;
        }
    }
    free(zeroed);
    check(ok, "malloc-realloc-calloc");
}

static void test_format(void)
{
    char buf[128];

    snprintf(buf, sizeof(buf), "%s %d %x %o %05d %-4s", "hi", -7, 255, 8, 42, "ab");
    check(strcmp(buf, "hi -7 ff 10 00042 ab  ") == 0, "snprintf-flags");
    snprintf(buf, sizeof(buf), "%ld %lu", 123456L, 4000000000UL);
    check(strcmp(buf, "123456 4000000000") == 0, "snprintf-long");
}

static void test_stdio(void)
{
    FILE *fp;
    char line[32];
    char data[64];
    size_t got;
    struct v7_stat st;

    fp = fopen("/tmp/libc_io_test", "w");
    check(fp != NULL, "fopen-write");
    if (fp == NULL) {
        return;
    }
    fputs("first line\n", fp);
    fwrite("second\n", 1, 7, fp);
    fclose(fp);
    fp = fopen("/tmp/libc_io_test", "r");
    check(fp != NULL, "fopen-read");
    if (fp == NULL) {
        return;
    }
    check(fgets(line, sizeof(line), fp) != NULL && strcmp(line, "first line\n") == 0,
          "fgets");
    got = fread(data, 1, 7, fp);
    data[got] = '\0';
    check(got == 7 && strcmp(data, "second\n") == 0, "fread");
    check(feof(fp) == 0, "feof-before-end");
    fclose(fp);
    check(v7_stat("/tmp/libc_io_test", &st) == 0 && st.st_size == 18, "v7_stat-size");
    check(fopen("/no/such/reunix/file", "r") == NULL, "fopen-missing");
}

int main(int argc, char **argv)
{
    struct v7_stat missing;
    char *value;
    int fd;

    check(argc == 2 && strcmp(argv[1], "arg1") == 0, "argc-argv");
    value = getenv("REUNIX_LIBC_VAR");
    check(value != NULL && strcmp(value, "value") == 0, "getenv");
    check(v7_getpid() > 0, "getpid");
    check(v7_time(NULL) > 0, "time");
    test_strings();
    test_malloc();
    test_format();
    test_stdio();
    fd = v7_open("/no/such/reunix/file", 0);
    check(fd < 0 && v7_errno == 2, "errno-enoent");
    check(v7_stat("/no/such/reunix/file", &missing) < 0 && v7_errno == 2,
          "stat-errno");
    if (failures != 0) {
        printf("LIBC_SUMMARY failures=%d\n", failures);
        return 1;
    }
    printf("LIBC_SUMMARY failures=0\n");
    return 42;
}
