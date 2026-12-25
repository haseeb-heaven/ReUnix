/* ReUnix project code; not part of original Research Unix V7. */

#include "test_harness.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "ude/ude_platform.h"
#include "ude/utrash.h"

static void write_text(const char *path, const char *text)
{
    char error[UDE_ERROR_CAPACITY];
    (void)ude_platform_write_file(path, text, strlen(text), error, sizeof(error));
}

void ude_test_utrash(void)
{
    char root[UDE_PATH_CAPACITY];
    char trash[UDE_PATH_CAPACITY];
    char work[UDE_PATH_CAPACITY];
    char source[UDE_PATH_CAPACITY];
    char trashed[UDE_PATH_CAPACITY];
    char original[UDE_PATH_CAPACITY];
    char error[UDE_ERROR_CAPACITY];
    ude_path_information information;

    snprintf(root, sizeof(root), "/tmp/reunix-utrash-%d", (int)getpid());
    (void)ude_platform_remove_directory(root, error, sizeof(error));
    UDE_CHECK(ude_platform_create_directory(root, error, sizeof(error)));
    UDE_CHECK(ude_platform_join_path(trash, sizeof(trash), root, "trash"));
    UDE_CHECK(ude_platform_join_path(work, sizeof(work), root, "work"));
    UDE_CHECK(ude_platform_create_directory(trash, error, sizeof(error)));
    UDE_CHECK(ude_platform_create_directory(work, error, sizeof(error)));
    UDE_CHECK(ude_platform_join_path(source, sizeof(source), work, "note.txt"));
    UDE_CHECK(ude_platform_join_path(trashed, sizeof(trashed), trash, "note.txt"));
    write_text(source, "payload");
    UDE_CHECK(ude_platform_rename_path(source, trashed, error, sizeof(error)));

    /* Record and look up the original location. */
    UDE_CHECK(utrash_record(trash, "note.txt", source, error, sizeof(error)));
    UDE_CHECK(utrash_lookup(trash, "note.txt", original, sizeof(original)));
    UDE_CHECK(strcmp(original, source) == 0);

    /* A conflict at the destination must refuse the restore. */
    write_text(source, "conflict");
    UDE_CHECK(!utrash_restore(trash, "note.txt", work, error, sizeof(error)));
    UDE_CHECK(ude_platform_get_path_information(trashed, &information, error, sizeof(error)));

    /* Removing the conflict lets the restore succeed and forgets the entry. */
    UDE_CHECK(ude_platform_remove_file(source, error, sizeof(error)));
    UDE_CHECK(utrash_restore(trash, "note.txt", work, error, sizeof(error)));
    UDE_CHECK(ude_platform_get_path_information(source, &information, error, sizeof(error)));
    UDE_CHECK(!utrash_lookup(trash, "note.txt", original, sizeof(original)));

    /* Forget removes metadata without touching the file. */
    write_text(source, "again");
    UDE_CHECK(ude_platform_rename_path(source, trashed, error, sizeof(error)));
    UDE_CHECK(utrash_record(trash, "note.txt", source, error, sizeof(error)));
    UDE_CHECK(utrash_forget(trash, "note.txt"));
    UDE_CHECK(!utrash_lookup(trash, "note.txt", original, sizeof(original)));

    UDE_CHECK(ude_platform_join_path(original, sizeof(original), trash, ".trash_index"));
    (void)ude_platform_remove_file(original, error, sizeof(error));
    (void)ude_platform_remove_file(trashed, error, sizeof(error));
    (void)ude_platform_remove_directory(trash, error, sizeof(error));
    (void)ude_platform_remove_directory(work, error, sizeof(error));
    (void)ude_platform_remove_directory(root, error, sizeof(error));
}
