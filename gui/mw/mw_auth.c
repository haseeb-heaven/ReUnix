/* ReUnix project code; not part of original Research Unix V7.
 *
 * Pure-C11 multi-user account lookup, salted SHA-256 password verification,
 * and per-user configuration path resolution.
 */

#include <stdio.h>
#include <string.h>

#include "mw/mw_auth.h"
#include "mw/mw_config.h"
#ifdef REUNIX
#include "mw/mw_fs.h"
#endif

static uint32_t rotr32(uint32_t x, uint32_t n)
{
    return (x >> n) | (x << (32U - n));
}

static uint32_t load_be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) |
           ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8) |
           (uint32_t)p[3];
}

static void store_be32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static const uint32_t SHA256_K[64] = {
    0x428a2f98U, 0x71374491U, 0xb5c0fbcfU, 0xe9b5dba5U,
    0x3956c25bU, 0x59f111f1U, 0x923f82a4U, 0xab1c5ed5U,
    0xd807aa98U, 0x12835b01U, 0x243185beU, 0x550c7dc3U,
    0x72be5d74U, 0x80deb1feU, 0x9bdc06a7U, 0xc19bf174U,
    0xe49b69c1U, 0xefbe4786U, 0x0fc19dc6U, 0x240ca1ccU,
    0x2de92c6fU, 0x4a7484aaU, 0x5cb0a9dcU, 0x76f988daU,
    0x983e5152U, 0xa831c66dU, 0xb00327c8U, 0xbf597fc7U,
    0xc6e00bf3U, 0xd5a79147U, 0x06ca6351U, 0x14292967U,
    0x27b70a85U, 0x2e1b2138U, 0x4d2c6dfcU, 0x53380d13U,
    0x650a7354U, 0x766a0abbU, 0x81c2c92eU, 0x92722c85U,
    0xa2bfe8a1U, 0xa81a664bU, 0xc24b8b70U, 0xc76c51a3U,
    0xd192e819U, 0xd6990624U, 0xf40e3585U, 0x106aa070U,
    0x19a4c116U, 0x1e376c08U, 0x2748774cU, 0x34b0bcb5U,
    0x391c0cb3U, 0x4ed8aa4aU, 0x5b9cca4fU, 0x682e6ff3U,
    0x748f82eeU, 0x78a5636fU, 0x84c87814U, 0x8cc70208U,
    0x90befffaU, 0xa4506cebU, 0xbef9a3f7U, 0xc67178f2U
};

static void sha256_transform(uint32_t state[8], const uint8_t block[64])
{
    uint32_t w[64];
    uint32_t a, b, c, d, e, f, g, h;
    int i;

    for (i = 0; i < 16; i++)
        w[i] = load_be32(block + (size_t)i * 4U);
    for (i = 16; i < 64; i++) {
        uint32_t s0 = rotr32(w[i - 15], 7U) ^ rotr32(w[i - 15], 18U) ^ (w[i - 15] >> 3);
        uint32_t s1 = rotr32(w[i - 2], 17U) ^ rotr32(w[i - 2], 19U) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }

    a = state[0];
    b = state[1];
    c = state[2];
    d = state[3];
    e = state[4];
    f = state[5];
    g = state[6];
    h = state[7];

    for (i = 0; i < 64; i++) {
        uint32_t S1 = rotr32(e, 6U) ^ rotr32(e, 11U) ^ rotr32(e, 25U);
        uint32_t ch = (e & f) ^ ((~e) & g);
        uint32_t temp1 = h + S1 + ch + SHA256_K[i] + w[i];
        uint32_t S0 = rotr32(a, 2U) ^ rotr32(a, 13U) ^ rotr32(a, 22U);
        uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint32_t temp2 = S0 + maj;

        h = g;
        g = f;
        f = e;
        e = d + temp1;
        d = c;
        c = b;
        b = a;
        a = temp1 + temp2;
    }

    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
    state[5] += f;
    state[6] += g;
    state[7] += h;
}

void mw_sha256(const uint8_t *data, size_t len, uint8_t out[32])
{
    uint32_t state[8] = {
        0x6a09e667U, 0xbb67ae85U, 0x3c6ef372U, 0xa54ff53aU,
        0x510e527fU, 0x9b05688cU, 0x1f83d9abU, 0x5be0cd19U
    };
    uint8_t block[64];
    size_t pos = 0;
    size_t rem;
    uint64_t bit_len = (uint64_t)len * 8U;
    int i;

    while (len - pos >= 64U) {
        sha256_transform(state, data + pos);
        pos += 64U;
    }

    rem = len - pos;
    memset(block, 0, sizeof(block));
    if (rem > 0U && data != NULL)
        memcpy(block, data + pos, rem);
    block[rem] = 0x80U;

    if (rem >= 56U) {
        sha256_transform(state, block);
        memset(block, 0, sizeof(block));
    }

    for (i = 0; i < 8; i++)
        block[56 + i] = (uint8_t)(bit_len >> (56 - i * 8));
    sha256_transform(state, block);

    for (i = 0; i < 8; i++)
        store_be32(out + (size_t)i * 4U, state[i]);
}

static void digest_to_hex(const uint8_t digest[32], char hex[65])
{
    static const char HEX[] = "0123456789abcdef";
    size_t i;

    for (i = 0; i < 32U; i++) {
        hex[i * 2U] = HEX[(digest[i] >> 4) & 0x0fU];
        hex[i * 2U + 1U] = HEX[digest[i] & 0x0fU];
    }
    hex[64] = '\0';
}

static int valid_salt(const char *salt)
{
    size_t i;

    if (salt == NULL || salt[0] == '\0')
        return 0;
    for (i = 0; salt[i] != '\0'; i++) {
        if (salt[i] == '$' || salt[i] == ':' || salt[i] == '\n' || salt[i] == '\r')
            return 0;
    }
    return i <= 24U;
}

int mw_auth_hash_password(const char *password, const char *salt,
                          char *out, size_t out_cap)
{
    uint8_t buf[256];
    uint8_t digest[32];
    char hex[65];
    size_t slen;
    size_t plen;
    size_t needed;

    if (password == NULL || out == NULL || !valid_salt(salt))
        return 0;
    slen = strlen(salt);
    plen = strlen(password);
    if (slen + 1U + plen > sizeof(buf))
        return 0;

    memcpy(buf, salt, slen);
    buf[slen] = ':';
    memcpy(buf + slen + 1U, password, plen);
    mw_sha256(buf, slen + 1U + plen, digest);
    digest_to_hex(digest, hex);

    needed = 3U + slen + 1U + 64U + 1U;
    if (out_cap < needed)
        return 0;
    snprintf(out, out_cap, "$5$%s$%s", salt, hex);
    return 1;
}

int mw_auth_verify_hash(const char *password, const char *stored_hash)
{
    char salt[28];
    char computed[MW_AUTH_HASH_MAX];
    const char *sep;
    size_t slen;
    size_t clen;
    size_t hlen;
    size_t i;
    unsigned char diff = 0;

    if (password == NULL || stored_hash == NULL || stored_hash[0] == '\0')
        return 0;
    if (stored_hash[0] == '!' || stored_hash[0] == '*')
        return 0;
    if (strncmp(stored_hash, "$5$", 3) != 0)
        return 0;

    sep = strchr(stored_hash + 3, '$');
    if (sep == NULL)
        return 0;
    slen = (size_t)(sep - (stored_hash + 3));
    if (slen == 0U || slen >= sizeof(salt))
        return 0;
    memcpy(salt, stored_hash + 3, slen);
    salt[slen] = '\0';

    if (!mw_auth_hash_password(password, salt, computed, sizeof(computed)))
        return 0;

    clen = strlen(computed);
    hlen = strlen(stored_hash);
    if (clen != hlen)
        return 0;

    for (i = 0; i < clen; i++)
        diff |= (unsigned char)(computed[i] ^ stored_hash[i]);
    return diff == 0U;
}

static int parse_int_strict(const char *s, int *out)
{
    int val = 0;
    size_t i = 0;

    if (s == NULL || s[0] == '\0')
        return 0;
    while (s[i] != '\0') {
        if (s[i] < '0' || s[i] > '9')
            return 0;
        val = val * 10 + (s[i] - '0');
        i++;
    }
    *out = val;
    return 1;
}

static void copy_field(char *dst, size_t cap, const char *start, const char *end)
{
    size_t n = (size_t)(end - start);

    if (cap == 0U)
        return;
    if (n >= cap)
        n = cap - 1U;
    if (n > 0U)
        memcpy(dst, start, n);
    dst[n] = '\0';
}

int mw_auth_parse_passwd_line(const char *line, mw_passwd_entry *out)
{
    const char *fstart[7];
    const char *fend[7];
    const char *p;
    char uid_buf[16];
    char gid_buf[16];
    int field = 0;
    int uid = 0;
    int gid = 0;

    if (line == NULL || out == NULL || line[0] == '\0' || line[0] == '#')
        return 0;

    memset(out, 0, sizeof(*out));
    p = line;
    fstart[0] = p;
    while (*p != '\0' && *p != '\n' && *p != '\r') {
        if (*p == ':') {
            fend[field] = p;
            field++;
            if (field >= 7)
                return 0;
            fstart[field] = p + 1;
        }
        p++;
    }
    fend[field] = p;
    if (field != 6)
        return 0;

    copy_field(out->name, sizeof(out->name), fstart[0], fend[0]);
    copy_field(uid_buf, sizeof(uid_buf), fstart[2], fend[2]);
    copy_field(gid_buf, sizeof(gid_buf), fstart[3], fend[3]);
    copy_field(out->gecos, sizeof(out->gecos), fstart[4], fend[4]);
    copy_field(out->home, sizeof(out->home), fstart[5], fend[5]);
    copy_field(out->shell, sizeof(out->shell), fstart[6], fend[6]);

    if (out->name[0] == '\0')
        return 0;
    if (!parse_int_strict(uid_buf, &uid) || !parse_int_strict(gid_buf, &gid))
        return 0;
    out->uid = uid;
    out->gid = gid;
    return 1;
}

static int read_auth_file(const char *path, char *buf, size_t cap)
{
    if (path == NULL || buf == NULL || cap < 2U)
        return -1;
#ifdef REUNIX
    return mw_fs_readfile(path, buf, (int)cap);
#else
    {
        FILE *fp = fopen(path, "rb");
        size_t n;

        if (fp == NULL)
            return -1;
        n = fread(buf, 1U, cap - 1U, fp);
        fclose(fp);
        buf[n] = '\0';
        return (int)n;
    }
#endif
}

static int find_passwd_impl(const char *passwd_path, const char *username,
                            int match_uid, int target_uid, mw_passwd_entry *out)
{
    char buf[2048];
    const char *p;

    if (read_auth_file(passwd_path, buf, sizeof(buf)) <= 0)
        return 0;

    p = buf;
    while (*p != '\0') {
        char line[192];
        size_t n = 0;
        mw_passwd_entry ent;

        while (*p != '\0' && *p != '\n' && n + 1U < sizeof(line))
            line[n++] = *p++;
        while (*p != '\0' && *p != '\n')
            p++;
        if (*p == '\n')
            p++;
        line[n] = '\0';

        if (mw_auth_parse_passwd_line(line, &ent)) {
            int hit = match_uid ? (ent.uid == target_uid)
                                : (username != NULL && strcmp(ent.name, username) == 0);
            if (hit) {
                if (out != NULL)
                    *out = ent;
                return 1;
            }
        }
    }
    return 0;
}

int mw_auth_find_user(const char *passwd_path, const char *username,
                      mw_passwd_entry *out)
{
    if (username == NULL || username[0] == '\0')
        return 0;
    return find_passwd_impl(passwd_path, username, 0, 0, out);
}

int mw_auth_find_uid(const char *passwd_path, int uid, mw_passwd_entry *out)
{
    return find_passwd_impl(passwd_path, NULL, 1, uid, out);
}

int mw_auth_authenticate(const char *shadow_path, const char *username,
                         const char *password)
{
    char buf[2048];
    const char *p;

    if (username == NULL || username[0] == '\0' || password == NULL)
        return 0;
    if (read_auth_file(shadow_path, buf, sizeof(buf)) <= 0)
        return 0;

    p = buf;
    while (*p != '\0') {
        char line[192];
        size_t n = 0;
        const char *c1;
        const char *c2;
        char user[MW_AUTH_NAME_MAX];
        char hash[MW_AUTH_HASH_MAX];

        while (*p != '\0' && *p != '\n' && n + 1U < sizeof(line))
            line[n++] = *p++;
        while (*p != '\0' && *p != '\n')
            p++;
        if (*p == '\n')
            p++;
        line[n] = '\0';

        if (line[0] == '\0' || line[0] == '#')
            continue;
        c1 = strchr(line, ':');
        if (c1 == NULL)
            continue;
        c2 = strchr(c1 + 1, ':');
        if (c2 == NULL)
            c2 = line + strlen(line);
        copy_field(user, sizeof(user), line, c1);
        copy_field(hash, sizeof(hash), c1 + 1, c2);
        if (strcmp(user, username) == 0)
            return mw_auth_verify_hash(password, hash);
    }
    return 0;
}

void mw_auth_user_config_path(const mw_passwd_entry *entry,
                              char *out, size_t out_cap)
{
    size_t hlen;
    const char *suffix = "/.ude.conf";
    size_t slen = strlen(suffix);

    if (out == NULL || out_cap == 0U)
        return;
    if (entry != NULL && entry->home[0] == '/') {
        hlen = strlen(entry->home);
        if (hlen > 1U && entry->home[hlen - 1U] == '/')
            hlen--;
        if (hlen + slen + 1U <= out_cap) {
            memcpy(out, entry->home, hlen);
            memcpy(out + hlen, suffix, slen);
            out[hlen + slen] = '\0';
            return;
        }
    }
    snprintf(out, out_cap, "%s", MW_CONFIG_PATH);
}
