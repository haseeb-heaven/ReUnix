/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_SYS_UN_H
#define _TRUEUNIX_SYS_UN_H

#include <sys/socket.h>

struct sockaddr_un {
    sa_family_t sun_family;
    char        sun_path[108];
};

#endif
