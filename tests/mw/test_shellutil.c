/* ReUnix project code; not part of original Research Unix V7.
 *
 * Host tests for the pure path and command-line helpers used by the
 * Microwindows desktop shell.
 */

#include <stdio.h>
#include <string.h>

#include "mw/mw_shellutil.h"

static int failures;

static void expect_string(const char *label, const char *actual, const char *expected)
{
    if (strcmp(actual, expected) != 0) {
        printf("FAIL %s: got \"%s\", want \"%s\"\n", label, actual, expected);
        failures++;
    }
}

static void expect_int(const char *label, int actual, int expected)
{
    if (actual != expected) {
        printf("FAIL %s: got %d, want %d\n", label, actual, expected);
        failures++;
    }
}

static void test_normalize(void)
{
    char path[MW_PATH_MAX];

    strcpy(path, "/a/b/../c");
    mw_path_normalize(path, sizeof(path));
    expect_string("parent segment", path, "/a/c");

    strcpy(path, "//a///b/./");
    mw_path_normalize(path, sizeof(path));
    expect_string("collapse separators", path, "/a/b");

    strcpy(path, "/");
    mw_path_normalize(path, sizeof(path));
    expect_string("root", path, "/");

    strcpy(path, "/..");
    mw_path_normalize(path, sizeof(path));
    expect_string("root parent", path, "/");

    strcpy(path, "/usr/local/../include");
    mw_path_normalize(path, sizeof(path));
    expect_string("nested parent", path, "/usr/include");
}

static void test_join(void)
{
    char path[MW_PATH_MAX];

    mw_path_join(path, sizeof(path), "/", "bin");
    expect_string("join root", path, "/bin");

    mw_path_join(path, sizeof(path), "/usr", "/etc");
    expect_string("absolute name wins", path, "/etc");

    mw_path_join(path, sizeof(path), "/usr/local", "../lib");
    expect_string("join parent", path, "/usr/lib");

    mw_path_join(path, sizeof(path), "/tmp", "");
    expect_string("join empty", path, "/tmp");
}

static void test_basename(void)
{
    expect_string("basename path", mw_path_basename("/usr/bin/sh"), "sh");
    expect_string("basename bare", mw_path_basename("motd"), "motd");
    expect_string("basename root", mw_path_basename("/"), "");
}

static void test_parse_args(void)
{
    char line[] = "  ls   -l /usr  ";
    char *argv[4];
    int count = mw_parse_args(line, argv, 4);

    expect_int("arg count", count, 3);
    if (count == 3) {
        expect_string("argv0", argv[0], "ls");
        expect_string("argv1", argv[1], "-l");
        expect_string("argv2", argv[2], "/usr");
    }

    {
        char overflow[] = "a b c";
        char *small[2];

        expect_int("overflow", mw_parse_args(overflow, small, 2), -1);
    }
}

int main(void)
{
    test_normalize();
    test_join();
    test_basename();
    test_parse_args();
    if (failures != 0) {
        printf("%d check(s) failed\n", failures);
        return 1;
    }
    printf("mw shell helpers: all checks passed\n");
    return 0;
}
