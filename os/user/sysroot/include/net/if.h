/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_NET_IF_H
#define _TRUEUNIX_NET_IF_H

#include <sys/types.h>

#define IFNAMSIZ 16
#define IF_NAMESIZE IFNAMSIZ

struct if_nameindex {
    unsigned int if_index;
    char *if_name;
};

unsigned int if_nametoindex(const char *name);
char *if_indextoname(unsigned int index, char *name);
struct if_nameindex *if_nameindex(void);
void if_freenameindex(struct if_nameindex *entries);

#endif
