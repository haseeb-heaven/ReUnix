/* ReUnix project code; not part of original Research Unix V7. */
#ifndef MW_AUTH_H
#define MW_AUTH_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MW_AUTH_PASSWD_PATH "/etc/passwd"
#define MW_AUTH_SHADOW_PATH "/etc/shadow"
#define MW_AUTH_GROUP_PATH  "/etc/group"

#define MW_AUTH_NAME_MAX  32
#define MW_AUTH_HOME_MAX  64
#define MW_AUTH_SHELL_MAX 64
#define MW_AUTH_HASH_MAX  96

typedef struct {
    char name[MW_AUTH_NAME_MAX];
    int  uid;
    int  gid;
    char gecos[MW_AUTH_HOME_MAX];
    char home[MW_AUTH_HOME_MAX];
    char shell[MW_AUTH_SHELL_MAX];
} mw_passwd_entry;

/* Compute SHA-256 digest (32 bytes) of input bytes. */
void mw_sha256(const uint8_t *data, size_t len, uint8_t out[32]);

/* Format salted SHA-256 password hash "$5$<salt>$<64-hex>". */
int mw_auth_hash_password(const char *password, const char *salt,
                          char *out, size_t out_cap);

/* Constant-time verification of plaintext password against stored hash.
 * Rejects locked/disabled entries starting with '!' or '*' or empty. */
int mw_auth_verify_hash(const char *password, const char *stored_hash);

/* Parse a single /etc/passwd line. Returns 1 on success, 0 if malformed/comment. */
int mw_auth_parse_passwd_line(const char *line, mw_passwd_entry *out);

/* Look up user by name in passwd_path. Returns 1 if found, 0 otherwise. */
int mw_auth_find_user(const char *passwd_path, const char *username,
                      mw_passwd_entry *out);

/* Look up user by uid in passwd_path. Returns 1 if found, 0 otherwise. */
int mw_auth_find_uid(const char *passwd_path, int uid, mw_passwd_entry *out);

/* Verify username + password against shadow_path (or passwd_path fallback).
 * Returns 1 if valid and account is unlocked, 0 otherwise. */
int mw_auth_authenticate(const char *shadow_path, const char *username,
                         const char *password);

/* Build "<home>/.ude.conf" (or "/etc/ude.conf" fallback if home empty/overflow). */
void mw_auth_user_config_path(const mw_passwd_entry *entry,
                              char *out, size_t out_cap);

#ifdef __cplusplus
}
#endif

#endif
