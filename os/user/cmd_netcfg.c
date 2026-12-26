/* ReUnix project code; not part of original Research Unix V7. */
/*
 * /usr/bin/netcfg - network configuration manager for the ReUnix NE2000
 * interface. Reads /etc/net.conf (address, netmask, gateway, nameserver,
 * hostname), applies it through the kernel netconf socketcall, and writes
 * /etc/resolv.conf and /etc/hostname.
 *   netcfg apply
 *   netcfg show
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include "v7_sys.h"

#define NETCONF "/etc/net.conf"

struct netcfg_state {
    unsigned char ip[4];
    unsigned char mask[4];
    unsigned char gw[4];
    unsigned char mac[6];
    char nameserver[32];
    char hostname[32];
    int up;
    int have_addr;
};

struct netcfg_parts {
    unsigned char ip[4];
    unsigned char mask[4];
    unsigned char gw[4];
    char nameserver[32];
    char hostname[32];
    int have_addr;
};

static int parse_ip(const char *s, unsigned char out[4])
{
    int part = 0;
    int val = 0;
    int digits = 0;
    const char *p = s;

    for (;;) {
        if (*p >= '0' && *p <= '9') {
            val = val * 10 + (*p - '0');
            if (val > 255)
                return -1;
            digits = 1;
        } else if (*p == '.' || *p == '\0' || *p == ' ' || *p == '\t' ||
                   *p == '\n' || *p == '\r') {
            if (!digits || part > 3)
                return -1;
            out[part++] = (unsigned char)val;
            val = 0;
            digits = 0;
            if (*p == '.') {
                p++;
                continue;
            }
            break;
        } else {
            return -1;
        }
        p++;
    }
    return part == 4 ? 0 : -1;
}

static int netconf_op(int set, struct netcfg_state *st)
{
    struct v7_sock_req req;
    struct v7_netconf c;

    memset(&req, 0, sizeof(req));
    memset(&c, 0, sizeof(c));
    if (set) {
        memcpy(c.ip, st->ip, 4);
        memcpy(c.mask, st->mask, 4);
        memcpy(c.gw, st->gw, 4);
    }
    req.op = V7_SOCKOP_NETCONF;
    req.a0 = set;
    req.a1 = (int)sizeof(c);
    req.buf = &c;
    if (v7_socketcall(&req) < 0)
        return -1;
    memcpy(st->ip, c.ip, 4);
    memcpy(st->mask, c.mask, 4);
    memcpy(st->gw, c.gw, 4);
    memcpy(st->mac, c.mac, 6);
    st->up = c.up;
    return 0;
}

static void write_text(const char *path, const char *text)
{
    FILE *f = fopen(path, "w");

    if (f == NULL)
        return;
    fputs(text, f);
    fclose(f);
}

static void fmt_ip(char *buf, int cap, const unsigned char ip[4])
{
    snprintf(buf, (size_t)cap, "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
}

static void show_state(const struct netcfg_state *st)
{
    char a[20];
    char m[20];
    char g[20];

    fmt_ip(a, (int)sizeof(a), st->ip);
    fmt_ip(m, (int)sizeof(m), st->mask);
    fmt_ip(g, (int)sizeof(g), st->gw);
    printf("NETCFG_STATE up=%d address=%s netmask=%s gateway=%s mac=%02x:%02x:%02x:%02x:%02x:%02x\n",
           st->up, a, m, g, st->mac[0], st->mac[1], st->mac[2], st->mac[3], st->mac[4], st->mac[5]);
}

static int token_copy(const char *src, char *dst, int cap)
{
    int i = 0;

    while (src[i] && src[i] != '\n' && src[i] != ' ' && src[i] != '\t' && i + 1 < cap) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
    return i;
}

static void apply_key(struct netcfg_parts *cfg, const char *key, const char *val)
{
    if (strcmp(key, "address") == 0) {
        if (parse_ip(val, cfg->ip) == 0)
            cfg->have_addr = 1;
    } else if (strcmp(key, "netmask") == 0) {
        parse_ip(val, cfg->mask);
    } else if (strcmp(key, "gateway") == 0) {
        parse_ip(val, cfg->gw);
    } else if (strcmp(key, "nameserver") == 0) {
        token_copy(val, cfg->nameserver, (int)sizeof(cfg->nameserver));
    } else if (strcmp(key, "hostname") == 0) {
        token_copy(val, cfg->hostname, (int)sizeof(cfg->hostname));
    }
}

static int load_net_conf(struct netcfg_parts *cfg)
{
    FILE *f = fopen(NETCONF, "r");
    char line[128];

    if (f == NULL)
        return -1;
    while (fgets(line, sizeof(line), f) != NULL) {
        char key[32];
        const char *p = line;

        while (*p == ' ' || *p == '\t')
            p++;
        if (*p == '#' || *p == '\n' || *p == '\0')
            continue;
        {
            int i = 0;
            while (*p && *p != ' ' && *p != '\t' && *p != '\n' && i < 31) {
                key[i] = *p;
                i++;
                p++;
            }
            key[i] = '\0';
        }
        while (*p == ' ' || *p == '\t')
            p++;
        apply_key(cfg, key, p);
    }
    fclose(f);
    return 0;
}

static int cmd_apply(struct netcfg_state *st)
{
    struct netcfg_parts cfg;
    char a[20];
    char m[20];
    char g[20];
    char text[160];

    memset(&cfg, 0, sizeof(cfg));
    snprintf(cfg.hostname, sizeof(cfg.hostname), "reunix");
    if (load_net_conf(&cfg) < 0) {
        printf("NETCFG_FAIL cannot read %s\n", NETCONF);
        return 1;
    }
    if (!cfg.have_addr) {
        printf("NETCFG_FAIL no address in %s\n", NETCONF);
        return 1;
    }
    memcpy(st->ip, cfg.ip, 4);
    memcpy(st->mask, cfg.mask, 4);
    memcpy(st->gw, cfg.gw, 4);
    if (netconf_op(1, st) < 0) {
        printf("NETCFG_FAIL netconf set errno=%d\n", v7_errno);
        return 1;
    }
    fmt_ip(a, (int)sizeof(a), st->ip);
    fmt_ip(m, (int)sizeof(m), st->mask);
    fmt_ip(g, (int)sizeof(g), st->gw);
    snprintf(text, sizeof(text), "nameserver %s\n", cfg.nameserver);
    if (cfg.nameserver[0])
        write_text("/etc/resolv.conf", text);
    snprintf(text, sizeof(text), "%s\n", cfg.hostname);
    write_text("/etc/hostname", text);
    snprintf(text, sizeof(text), "up=%d address=%s netmask=%s gateway=%s nameserver=%s\n",
             st->up, a, m, g, cfg.nameserver);
    write_text("/etc/net.state", text);
    printf("NETCFG_APPLIED up=%d address=%s netmask=%s gateway=%s nameserver=%s hostname=%s\n",
           st->up, a, m, g, cfg.nameserver, cfg.hostname);
    return 0;
}

int main(int argc, char **argv)
{
    struct netcfg_state st;

    if (argc < 2 || (strcmp(argv[1], "apply") != 0 && strcmp(argv[1], "show") != 0)) {
        printf("usage: netcfg <apply|show>\n");
        return 1;
    }
    memset(&st, 0, sizeof(st));
    if (netconf_op(0, &st) < 0) {
        printf("NETCFG_FAIL netconf errno=%d\n", v7_errno);
        return 1;
    }
    if (strcmp(argv[1], "show") == 0) {
        show_state(&st);
        return 0;
    }
    return cmd_apply(&st);
}
