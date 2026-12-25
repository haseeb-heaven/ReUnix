/* ReUnix project code; not part of original Research Unix V7. */
#define _POSIX_C_SOURCE 200809L
/* Host tests for PBKDF2-HMAC-SHA256 password hashing and shadow accounts. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <v7_auth.h>

static int failures = 0;

static void expect(int condition, const char *message)
{
    if (!condition) {
        fprintf(stderr, "FAIL %s\n", message);
        failures++;
    }
}

static void print_hex(const unsigned char *data, size_t length)
{
    for (size_t i = 0; i < length; i++) {
        printf("%02x", data[i]);
    }
}

static void check_vector(const char *password, const char *salt,
                         unsigned rounds, const char *expected)
{
    unsigned char digest[REUNIX_AUTH_HASH_BYTES];
    char hex[REUNIX_AUTH_HASH_BYTES * 2 + 1];
    static const char digits[] = "0123456789abcdef";

    reunix_pbkdf2_sha256(password, (const unsigned char *)salt,
                         strlen(salt), rounds, digest);
    for (size_t i = 0; i < REUNIX_AUTH_HASH_BYTES; i++) {
        hex[i * 2] = digits[digest[i] >> 4];
        hex[i * 2 + 1] = digits[digest[i] & 0x0f];
    }
    hex[REUNIX_AUTH_HASH_BYTES * 2] = '\0';
    if (strcmp(hex, expected) != 0) {
        fprintf(stderr, "FAIL pbkdf2 rounds=%u got %s\n", rounds, hex);
        failures++;
    }
}

static void test_hash(void)
{
    const unsigned char salt[REUNIX_AUTH_SALT_BYTES] = {
        0x00, 0x01, 0x02, 0x03, 0x04, 0x05,
        0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b
    };
    char hash[160];
    char other[160];

    check_vector("password", "salt", 1,
                 "120fb6cffcf8b32c43e7225256c4f837a86548c92ccc35480805987cb70be17b");
    check_vector("password", "salt", 2,
                 "ae4d0c95af6b46d32d0adff928f06dd02a303f8ef3c251dfd6e2d85a95474c43");
    check_vector("password", "salt", 4096,
                 "c5e478d59288c841aa530db6845c4c8d962893a001ce4e11a4963873aa98134a");

    expect(reunix_make_password_hash("hello", salt, hash, sizeof(hash)) == 0,
           "make hash");
    expect(strncmp(hash, "$r1$5000$000102030405060708090a0b$", 34) == 0,
           "hash format prefix");
    expect(reunix_verify_password("hello", hash) == 1, "verify correct password");
    expect(reunix_verify_password("wrong", hash) == 0, "verify wrong password");
    expect(reunix_password_locked("!locked") == 1, "locked marker");
    expect(reunix_password_locked("*") == 1, "asterisk marker");
    expect(reunix_password_locked("") == 1, "empty marker");

    expect(reunix_make_password_hash("hello", salt, other, sizeof(other)) == 0 &&
           strcmp(hash, other) == 0, "deterministic salt");
    print_hex(salt, REUNIX_AUTH_SALT_BYTES);
    printf("\n");
}

static void test_accounts(void)
{
    char path[256];
    char root[64];
    char hash[160];
    const unsigned char salt[REUNIX_AUTH_SALT_BYTES] = { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 };
    struct reunix_account account;
    FILE *fp;

    snprintf(root, sizeof(root), "/tmp/reunix-auth-test-%ld", (long)getpid());
    (void)rmdir(root);
    expect(mkdir(root, 0700) == 0, "mkdir temp");
    snprintf(path, sizeof(path), "%s/passwd", root);
    fp = fopen(path, "w");
    expect(fp != NULL, "write passwd");
    if (fp != NULL) {
        fputs("root:x:0:0:Root:/:/bin/sh\n", fp);
        fputs("alice:x:1000:1000:Alice:/home/alice:/bin/sh\n", fp);
        fclose(fp);
    }
    expect(reunix_make_password_hash("secret", salt, hash, sizeof(hash)) == 0,
           "make alice hash");
    setenv("REUNIX_ETC", root, 1);
    expect(reunix_find_account("alice", &account) == 1, "find alice");
    expect(account.uid == 1000 && account.gid == 1000, "alice ids");
    expect(strcmp(account.home, "/home/alice") == 0, "alice home");
    expect(reunix_find_account_uid(1000, &account) == 1, "find uid 1000");
    expect(reunix_set_shadow_hash("alice", hash) == 0, "set shadow");
    expect(reunix_check_login("alice", "secret") == 1, "alice login ok");
    expect(reunix_check_login("alice", "bad") == 0, "alice login bad");
    expect(reunix_check_login("nobody", "secret") == 0, "missing account");
    expect(reunix_set_shadow_hash("alice", "!locked") == 0, "lock alice");
    expect(reunix_check_login("alice", "secret") == 0, "locked login denied");
    expect(reunix_remove_shadow_entry("alice") == 0, "remove shadow");
    {
        char line[128];
        int found = 0;
        snprintf(path, sizeof(path), "%s/shadow", root);
        fp = fopen(path, "r");
        if (fp != NULL) {
            while (fgets(line, sizeof(line), fp) != NULL) {
                if (strncmp(line, "alice:", 6) == 0) {
                    found = 1;
                }
            }
            fclose(fp);
        }
        expect(!found, "alice shadow entry removed");
    }
    snprintf(path, sizeof(path), "%s/shadow", root);
    (void)unlink(path);
    snprintf(path, sizeof(path), "%s/passwd", root);
    (void)unlink(path);
    (void)rmdir(root);
}

int main(void)
{
    test_hash();
    test_accounts();
    if (failures != 0) {
        fprintf(stderr, "FAIL auth tests: %d failures\n", failures);
        return 1;
    }
    printf("PASS auth\n");
    return 0;
}
