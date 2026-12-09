/* ReUnix project code; not part of original Research Unix V7. */

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#include "test_harness.h"
#include "sha256.h"

#ifndef REUNIX_SOURCE_ROOT
#define REUNIX_SOURCE_ROOT "."
#endif

#define REUNIX_MANIFEST_PATH REUNIX_SOURCE_ROOT "/vendor/unix-v7/MANIFEST.sha256"
#define REUNIX_TUHS_MANIFEST_PATH REUNIX_SOURCE_ROOT "/vendor/unix-v7/TUHS_V7_ONLY.sha256"
#define REUNIX_V7X86_MANIFEST_PATH REUNIX_SOURCE_ROOT "/vendor/v7x86/MANIFEST.sha256"
#define REUNIX_MINIMUM_IMPORTED_FILES 1200
#define REUNIX_MANIFEST_LINE_CAPACITY 1024

static const char *const v7_source_directories[] = {
    "kernel",
    "userland",
    "utils",
    "shell",
};

static bool file_exists(const char *path)
{
    struct stat information;

    return stat(path, &information) == 0 && S_ISREG(information.st_mode);
}

static bool file_digest_matches(const char *path, const char *expected_hex)
{
    uint8_t digest[32];
    char actual_hex[65];

    if (!reunix_sha256_file(path, digest))
        return false;

    reunix_sha256_hex_encode(digest, actual_hex);
    if (strcmp(actual_hex, expected_hex) != 0) {
        fprintf(stderr, "DEBUG %s expected=%s actual=%s\n", path, expected_hex, actual_hex);
    }
    return strcmp(actual_hex, expected_hex) == 0;
}

static bool file_contains(const char *path, const char *needle)
{
    char window[8192];
    size_t needle_length = strlen(needle);
    size_t retained_length = 0;
    FILE *file;

    if (needle_length == 0 || needle_length >= sizeof(window))
        return false;

    file = fopen(path, "rb");
    if (file == NULL)
        return false;

    for (;;) {
        size_t read_length = fread(window + retained_length, 1, sizeof(window) - 1 - retained_length, file);
        size_t total_length = retained_length + read_length;

        if (read_length == 0)
            break;

        window[total_length] = '\0';
        if (strstr(window, needle) != NULL) {
            fclose(file);
            return true;
        }

        retained_length = total_length < needle_length ? total_length : needle_length - 1;
        memmove(window, window + total_length - retained_length, retained_length);
    }

    fclose(file);
    return false;
}

static bool read_manifest_entry(char *line, char *digest, char *path, size_t digest_capacity,
                                size_t path_capacity)
{
    size_t length = strlen(line);
    const char *separator;

    while (length > 0 && (line[length - 1] == '\n' || line[length - 1] == '\r'))
        line[--length] = '\0';

    if (length < 64 || digest_capacity < 65)
        return false;

    for (size_t index = 0; index < 64; index++) {
        digest[index] = line[index];
    }
    digest[64] = '\0';

    separator = strstr(line, "  ");
    if (separator == NULL)
        return false;

    separator += 2;
    if ((size_t)(separator - line) >= length || (length - 64) >= path_capacity)
        return false;

    snprintf(path, path_capacity, "%s", separator);
    return true;
}

static int verify_manifest_file(const char *manifest_path)
{
    char line[REUNIX_MANIFEST_LINE_CAPACITY];
    char digest[65];
    char path[REUNIX_MANIFEST_LINE_CAPACITY];
    char full_path[REUNIX_MANIFEST_LINE_CAPACITY * 2];
    int entry_count = 0;
    int missing_count = 0;
    int mismatched_count = 0;
    FILE *manifest = fopen(manifest_path, "rb");

    UDE_CHECK(manifest != NULL);
    if (manifest == NULL)
        return 0;

    while (fgets(line, sizeof(line), manifest) != NULL) {
        if (line[0] == '\0' || line[0] == '\n')
            continue;

        UDE_CHECK(read_manifest_entry(line, digest, path, sizeof(digest), sizeof(path)));
        entry_count++;

        snprintf(full_path, sizeof(full_path), "%s/%s", REUNIX_SOURCE_ROOT, path);
        if (!file_exists(full_path)) {
            missing_count++;
        } else if (!file_digest_matches(full_path, digest)) {
            fprintf(stderr, "vendor: checksum mismatch for %s\n", full_path);
            mismatched_count++;
        }
    }

    fclose(manifest);

    if (missing_count > 0)
        fprintf(stderr, "vendor: %d manifest entries are missing on disk\n", missing_count);

    UDE_CHECK_EQUAL_INT(0, missing_count);
    UDE_CHECK_EQUAL_INT(0, mismatched_count);
    return entry_count;
}

static void test_manifest_lists_existing_files(void)
{
    int total_count = verify_manifest_file(REUNIX_MANIFEST_PATH);
    int tuhs_count = verify_manifest_file(REUNIX_TUHS_MANIFEST_PATH);
    int x86_count = verify_manifest_file(REUNIX_V7X86_MANIFEST_PATH);

    UDE_CHECK(total_count >= REUNIX_MINIMUM_IMPORTED_FILES);
    UDE_CHECK(tuhs_count > 0);
    UDE_CHECK(x86_count > 0);
    UDE_CHECK_EQUAL_INT(total_count, tuhs_count + x86_count);
}

static void test_source_directories_are_marked(void)
{
    char path[REUNIX_MANIFEST_LINE_CAPACITY];

    for (size_t index = 0;
         index < sizeof(v7_source_directories) / sizeof(v7_source_directories[0]); index++) {
        snprintf(path, sizeof(path), "%s/%s/NOTICE.md", REUNIX_SOURCE_ROOT,
                 v7_source_directories[index]);
        UDE_CHECK(file_exists(path));
        UDE_CHECK(file_contains(path, "Original V7 Unix Code"));
        UDE_CHECK(file_contains(path, "not ReUnix code"));
    }
}

static void test_historical_entry_points_are_present(void)
{
    char path[REUNIX_MANIFEST_LINE_CAPACITY];

    snprintf(path, sizeof(path), "%s/kernel/sys/sysent.c", REUNIX_SOURCE_ROOT);
    UDE_CHECK(file_exists(path));
    UDE_CHECK(file_contains(path, "int\talarm()"));

    snprintf(path, sizeof(path), "%s/kernel/sys/trap.c", REUNIX_SOURCE_ROOT);
    UDE_CHECK(file_exists(path));
    UDE_CHECK(file_contains(path, "trap"));

    snprintf(path, sizeof(path), "%s/kernel/sys/sys1.c", REUNIX_SOURCE_ROOT);
    UDE_CHECK(file_exists(path));
    UDE_CHECK(file_contains(path, "sys"));

    snprintf(path, sizeof(path), "%s/shell/main.c", REUNIX_SOURCE_ROOT);
    UDE_CHECK(file_exists(path));
    UDE_CHECK(file_contains(path, "main("));

    snprintf(path, sizeof(path), "%s/utils/cat.c", REUNIX_SOURCE_ROOT);
    UDE_CHECK(file_exists(path));
    UDE_CHECK(file_contains(path, "main("));

    snprintf(path, sizeof(path), "%s/userland/include/stdio.h", REUNIX_SOURCE_ROOT);
    UDE_CHECK(file_exists(path));
    UDE_CHECK(file_contains(path, "FILE"));

    snprintf(path, sizeof(path), "%s/userland/libc/sys/write.s", REUNIX_SOURCE_ROOT);
    UDE_CHECK(file_exists(path));
    UDE_CHECK(file_contains(path, "write"));
}

static bool directory_contains_foreign_marker(const char *directory, int *scanned_count)
{
    char command[REUNIX_MANIFEST_LINE_CAPACITY * 2];
    char line[REUNIX_MANIFEST_LINE_CAPACITY];
    char path[REUNIX_MANIFEST_LINE_CAPACITY * 2];
    bool found = false;

    /* userland/v10 holds downstream ReUnix V10 ports, not original V7 source. */
    snprintf(command, sizeof(command),
             "find \"%s/%s\" -path \"%s/userland/v10\" -prune -o -type f -name 'NOTICE.md' -prune -o -type f -print",
             REUNIX_SOURCE_ROOT, directory, REUNIX_SOURCE_ROOT);

    FILE *listing = popen(command, "r");

    if (listing == NULL)
        return false;

    while (fgets(line, sizeof(line), listing) != NULL) {
        size_t length = strlen(line);

        while (length > 0 && (line[length - 1] == '\n' || line[length - 1] == '\r'))
            line[--length] = '\0';

        if (length == 0)
            continue;

        snprintf(path, sizeof(path), "%s", line);
        (*scanned_count)++;
        if (file_contains(path, "ReUnix project code"))
            found = true;
    }

    pclose(listing);
    return found;
}

static void test_imported_files_carry_no_project_header(void)
{
    int expected_total = verify_manifest_file(REUNIX_MANIFEST_PATH);
    int total_scanned = 0;

    for (size_t index = 0;
         index < sizeof(v7_source_directories) / sizeof(v7_source_directories[0]); index++) {
        int scanned_count = 0;

        UDE_CHECK(!directory_contains_foreign_marker(v7_source_directories[index],
                                                    &scanned_count));
        UDE_CHECK(scanned_count > 0);
        total_scanned += scanned_count;
    }

    /* Fail immediately if any untracked or unexpected file was added to historical trees. */
    UDE_CHECK_EQUAL_INT(expected_total, total_scanned);
}

static void test_historical_attribution_paths(void)
{
    static const char *const required_docs[] = {
        "docs/HISTORICAL_ATTRIBUTION.md",
        "vendor/unix-v7/PROVENANCE.md",
        "vendor/unix-v7/MANIFEST.sha256",
        "vendor/unix-v7/TUHS_V7_ONLY.sha256",
        "vendor/v7x86/PROVENANCE.md",
        "vendor/v7x86/MANIFEST.sha256",
        "vendor/v7x86/FILE_ORIGIN.tsv",
        "docs/MATERIALS_MANIFEST.md",
        "HISTORICAL_CHANGES.md",
        "THIRD_PARTY.md",
        "tools/verify-provenance.sh",
    };
    char attribution_path[REUNIX_MANIFEST_LINE_CAPACITY];

    for (size_t i = 0; i < sizeof(required_docs) / sizeof(required_docs[0]); i++) {
        char path[REUNIX_MANIFEST_LINE_CAPACITY];
        snprintf(path, sizeof(path), "%s/%s", REUNIX_SOURCE_ROOT, required_docs[i]);
        UDE_CHECK(file_exists(path));
    }

    snprintf(attribution_path, sizeof(attribution_path), "%s/docs/HISTORICAL_ATTRIBUTION.md",
             REUNIX_SOURCE_ROOT);
    UDE_CHECK(!file_contains(attribution_path, "vendor/original-v7"));
    UDE_CHECK(file_contains(attribution_path, "vendor/unix-v7/"));
    UDE_CHECK(file_contains(attribution_path, "vendor/v7x86/"));
    UDE_CHECK(file_contains(attribution_path, "Dennis M. Ritchie"));
    UDE_CHECK(file_contains(attribution_path, "Robert Nordier"));
}

void reunix_test_sha256(void);

void reunix_test_v7_sources(void)
{
    test_manifest_lists_existing_files();
    test_source_directories_are_marked();
    test_historical_entry_points_are_present();
    test_imported_files_carry_no_project_header();
    test_historical_attribution_paths();
}

int main(void)
{
    reunix_test_v7_sources();
    reunix_test_sha256();
    return ude_test_finish("vendor");
}
