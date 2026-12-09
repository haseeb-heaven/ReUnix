/* ReUnix project code; not part of original Research Unix V7. */

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "mw/mw_auth.h"

int main(void)
{
    uint8_t digest[32];
    char hash[MW_AUTH_HASH_MAX];
    char cfg_path[128];
    mw_passwd_entry ent;
    mw_passwd_entry bad_ent;
    FILE *fp;
    const char *passwd_tmp = "/tmp/reunix_test_passwd";
    const char *shadow_tmp = "/tmp/reunix_test_shadow";

    /* FIPS 180-4 SHA-256("abc") test vector */
    mw_sha256((const uint8_t *)"abc", 3U, digest);
    assert(digest[0] == 0xbaU && digest[1] == 0x78U &&
           digest[2] == 0x16U && digest[3] == 0xbfU &&
           digest[31] == 0xadU);

    /* Password hash + verify */
    assert(mw_auth_hash_password("reunix", "salt1234", hash, sizeof(hash)));
    assert(strncmp(hash, "$5$salt1234$", 12) == 0);
    assert(mw_auth_verify_hash("reunix", hash) == 1);
    assert(mw_auth_verify_hash("wrongpw", hash) == 0);
    assert(mw_auth_verify_hash("reunix", "!locked") == 0);
    assert(mw_auth_verify_hash("reunix", "*") == 0);
    assert(mw_auth_verify_hash("reunix", "") == 0);

    /* Parse passwd lines */
    assert(mw_auth_parse_passwd_line(
        "reunix:x:1000:1000:ReUnix User:/home/reunix:/bin/sh", &ent) == 1);
    assert(strcmp(ent.name, "reunix") == 0);
    assert(ent.uid == 1000 && ent.gid == 1000);
    assert(strcmp(ent.home, "/home/reunix") == 0);
    assert(mw_auth_parse_passwd_line("# comment", &bad_ent) == 0);
    assert(mw_auth_parse_passwd_line("bad:line", &bad_ent) == 0);

    mw_auth_user_config_path(&ent, cfg_path, sizeof(cfg_path));
    assert(strcmp(cfg_path, "/home/reunix/.ude.conf") == 0);
    mw_auth_user_config_path(NULL, cfg_path, sizeof(cfg_path));
    assert(strcmp(cfg_path, "/etc/ude.conf") == 0);

    /* File-backed passwd + shadow lookup */
    fp = fopen(passwd_tmp, "wb");
    assert(fp != NULL);
    fprintf(fp, "root:x:0:0:root:/:/bin/sh\n"
                "reunix:x:1000:1000:ReUnix Desktop:/home/reunix:/bin/sh\n"
                "locked:x:1001:1001:Locked:/home/locked:/bin/sh\n");
    fclose(fp);

    fp = fopen(shadow_tmp, "wb");
    assert(fp != NULL);
    fprintf(fp, "root:!locked:0:0:99999:7:::\n"
                "reunix:%s:0:0:99999:7:::\n"
                "locked:!:0:0:99999:7:::\n", hash);
    fclose(fp);

    assert(mw_auth_find_user(passwd_tmp, "reunix", &ent) == 1);
    assert(ent.uid == 1000 && ent.gid == 1000);
    assert(mw_auth_find_uid(passwd_tmp, 1000, &ent) == 1);
    assert(strcmp(ent.name, "reunix") == 0);
    assert(mw_auth_find_user(passwd_tmp, "nobody", &ent) == 0);

    assert(mw_auth_authenticate(shadow_tmp, "reunix", "reunix") == 1);
    assert(mw_auth_authenticate(shadow_tmp, "reunix", "bad") == 0);
    assert(mw_auth_authenticate(shadow_tmp, "root", "reunix") == 0);
    assert(mw_auth_authenticate(shadow_tmp, "locked", "") == 0);

    remove(passwd_tmp);
    remove(shadow_tmp);
    printf("mw_auth_tests: ok\n");
    return 0;
}
