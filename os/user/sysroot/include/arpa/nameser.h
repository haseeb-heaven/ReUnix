/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_ARPA_NAMESER_H
#define _TRUEUNIX_ARPA_NAMESER_H

#include <sys/types.h>

#define NS_C_IN     1
#define NS_C_CHAOS  3
#define NS_C_HS     4
#define NS_C_ANY    255
#define C_IN        NS_C_IN
#define C_CHAOS     NS_C_CHAOS
#define C_HS        NS_C_HS
#define C_ANY       NS_C_ANY

#define NS_T_A      1
#define NS_T_NS     2
#define NS_T_CNAME  5
#define NS_T_SOA    6
#define NS_T_PTR    12
#define NS_T_MX     15
#define NS_T_TXT    16
#define NS_T_AAAA   28
#define T_A         NS_T_A
#define T_AAAA      NS_T_AAAA

#define NS_PACKETSZ 512

typedef struct {
    unsigned int id;
    unsigned int flags;
    unsigned int qdcount;
    unsigned int ancount;
    unsigned int nscount;
    unsigned int arcount;
} HEADER;
#define T_NS NS_T_NS
#define T_MX NS_T_MX
#define T_TXT NS_T_TXT
#define T_SOA NS_T_SOA
#define NO_DATA 4
#define HOST_NOT_FOUND 1
#define NO_RECOVERY 3
#define GETSHORT(s, cp) do { (s) = (unsigned short)(((const unsigned char *)(cp))[0] << 8 | ((const unsigned char *)(cp))[1]); (cp) += 2; } while (0)
#define GETLONG(l, cp) do { (l) = ((unsigned long)((const unsigned char *)(cp))[0] << 24) | ((unsigned long)((const unsigned char *)(cp))[1] << 16) | ((unsigned long)((const unsigned char *)(cp))[2] << 8) | (unsigned long)((const unsigned char *)(cp))[3]; (cp) += 4; } while (0)
int dn_comp(const char *src, unsigned char *dst, int dstsiz, unsigned char **dnptrs, unsigned char **lastdnptr);
int dn_expand(const unsigned char *msg, const unsigned char *eomorig, const unsigned char *comp_dn, char *exp_dn, int length);
int ns_name_uncompress(const unsigned char *msg, const unsigned char *eom, const unsigned char *src, char *dst, size_t dstsiz);
int ns_name_compress(const char *src, unsigned char *dst, size_t dstsiz, const unsigned char **dnptrs, const unsigned char **lastdnptr);
int ns_name_skip(const unsigned char **ptrptr, const unsigned char *eom);
const char *ns_strerror(int result);

#endif
