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

#endif
