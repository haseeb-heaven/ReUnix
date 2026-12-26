/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_RESOLV_H
#define _TRUEUNIX_RESOLV_H

#include <sys/types.h>
#include <arpa/nameser.h>

#define RES_INIT 0x0001

struct __res_state {
    int retrans;
    int retry;
    unsigned long options;
    int nscount;
    int id;
    unsigned short flags;
};

typedef struct __res_state *res_state;

int res_init(void);
int res_ninit(res_state state);
void res_nclose(res_state state);
int res_query(const char *name, int class_number, int type, unsigned char *answer, int answer_length);
int res_search(const char *name, int class_number, int type, unsigned char *answer, int answer_length);
int res_nquery(res_state state, const char *name, int class_number, int type,
               unsigned char *answer, int answer_length);
const char *hstrerror(int error_number);

#endif
