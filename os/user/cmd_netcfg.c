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
        } else if (*p == '.' || *p == '\0' || *p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') {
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

static int netconf_op(int set, unsigned char ip[4], unsigned char mask[4],
                      unsigned char gw[4], unsigned char mac[6], int *up)
{
    struct v7_sock_req req;
    struct v7_netconf c;

    memset(&req, 0, sizeof(req));
    memset(&c, 0, sizeof(c));
    if (set) {
        memcpy(c.ip, ip, 4);
        memcpy(c.mask, mask, 4);
        memcpy(c.gw, gw, 4);
    }
    req.op = V7_SOCKOP_NETCONF;
    req.a0 = set;
    req.a1 = (int)sizeof(c);
    req.buf = &c;
    if (v7_socketcall(&req) < 0)
        return -1;
    memcpy(ip, c.ip, 4);
    memcpy(mask, c.mask, 4);
    memcpy(gw, c.gw, 4);
    memcpy(mac, c.mac, 6);
    *up = c.up;
    return 0;
}

static int write_text(const char *path, const char *text)
{
    FILE *f = fopen(path, "w");
    if (f == NULL)
        return -1;
    fputs(text, f);
    fclose(f);
    return 0;
}

static void fmt_ip(char *buf, unsigned char ip[4])
{
    snprintf(buf, 20, "%u.%u.%u.%u", ip[0], ip[1], ip[2], ip[3]);
}

int main(int argc, char **argv)
{
    unsigned char ip[4] = { 0, 0, 0, 0 };
    unsigned char mask[4] = { 0, 0, 0, 0 };
    unsigned char gw[4] = { 0, 0, 0, 0 };
    unsigned char mac[6] = { 0, 0, 0, 0, 0, 0 };
    char nameserver[32] = "";
    char hostname[32] = "reunix";
    int up = 0;
    char a[20], m[20], g[20], macbuf[32];
    char text[160];

    if (argc < 2 || (strcmp(argv[1], "apply") != 0 && strcmp(argv[1], "show") != 0)) {
        printf("usage: netcfg <apply|show>\n");
        return 1;
    }
    if (netconf_op(0, ip, mask, gw, mac, &up) < 0) {
        printf("NETCFG_FAIL netconf errno=%d\n", v7_errno);
        return 1;
    }
    if (strcmp(argv[1], "show") == 0) {
        fmt_ip(a, ip); fmt_ip(m, mask); fmt_ip(g, gw);
        printf("NETCFG_STATE up=%d address=%s netmask=%s gateway=%s mac=%02x:%02x:%02x:%02x:%02x:%02x\n",
               up, a, m, g, mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
        return 0;
    }
    {
        FILE *f = fopen(NETCONF, "r");
        char line[128];
        int have_addr = 0;

        if (f == NULL) {
            printf("NETCFG_FAIL cannot read %s\n", NETCONF);
            return 1;
        }
        while (fgets(line, sizeof(line), f) != NULL) {
            char *p = line;
            char key[32];
            int i = 0;

            while (*p == ' ' || *p == '\t')
                p++;
            if (*p == '#' || *p == '\n' || *p == '\0')
                continue;
            while (*p && *p != ' ' && *p != '\t' && *p != '\n' && i < 31)
                key[i++] = *p++;
            key[i] = '\0';
            while (*p == ' ' || *p == '\t')
                p++;
            if (strcmp(key, "address") == 0) {
                if (parse_ip(p, ip) == 0)
                    have_addr = 1;
            } else if (strcmp(key, "netmask") == 0) {
                parse_ip(p, mask);
            } else if (strcmp(key, "gateway") == 0) {
                parse_ip(p, gw);
            } else if (strcmp(key, "nameserver") == 0) {
                i = 0;
                while (p[i] && p[i] != '\n' && p[i] != ' ' && i < 31) {
                    nameserver[i] = p[i];
                    i++;
                }
                nameserver[i] = '\0';
            } else if (strcmp(key, "hostname") == 0) {
                i = 0;
                while (p[i] && p[i] != '\n' && p[i] != ' ' && i < 31) {
                    hostname[i] = p[i];
                    i++;
                }
                hostname[i] = '\0';
            }
        }
        fclose(f);
        if (!have_addr) {
            printf("NETCFG_FAIL no address in %s\n", NETCONF);
            return 1;
        }
    }
    if (netconf_op(1, ip, mask, gw, mac, &up) < 0) {
        printf("NETCFG_FAIL netconf set errno=%d\n", v7_errno);
        return 1;
    }
    fmt_ip(a, ip); fmt_ip(m, mask); fmt_ip(g, gw);
    snprintf(text, sizeof(text), "nameserver %s\n", nameserver);
    if (nameserver[0])
        write_text("/etc/resolv.conf", text);
    snprintf(text, sizeof(text), "%s\n", hostname);
    write_text("/etc/hostname", text);
    snprintf(text, sizeof(text), "up=%d address=%s netmask=%s gateway=%s nameserver=%s\n",
             up, a, m, g, nameserver);
    write_text("/etc/net.state", text);
    (void)macbuf;
    printf("NETCFG_APPLIED up=%d address=%s netmask=%s gateway=%s nameserver=%s hostname=%s\n",
           up, a, m, g, nameserver, hostname);
    return 0;
}
