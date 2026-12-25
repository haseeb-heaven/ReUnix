/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_SYS_SOCKET_H
#define _TRUEUNIX_SYS_SOCKET_H

#include <sys/types.h>

#define AF_UNIX      1
#define AF_LOCAL     AF_UNIX
#define AF_INET      2
#define PF_UNIX      AF_UNIX
#define PF_LOCAL     AF_UNIX
#define PF_INET      AF_INET

#define SOCK_STREAM  1
#define SOCK_DGRAM   2
#define SOCK_RAW     3

#define SHUT_RD      0
#define SHUT_WR      1
#define SHUT_RDWR    2

#define SOL_SOCKET   1
#define SO_PEERCRED  17

typedef uint16_t sa_family_t;

struct sockaddr {
    sa_family_t sa_family;
    char        sa_data[14];
};

struct ucred {
    pid_t pid;
    uid_t uid;
    gid_t gid;
};

int socket(int domain, int type, int protocol);
int socketpair(int domain, int type, int protocol, int sv[2]);
int bind(int sockfd, const struct sockaddr *addr, socklen_t addrlen);
int listen(int sockfd, int backlog);
int accept(int sockfd, struct sockaddr *addr, socklen_t *addrlen);
int connect(int sockfd, const struct sockaddr *addr, socklen_t addrlen);
ssize_t send(int sockfd, const void *buf, size_t len, int flags);
ssize_t recv(int sockfd, void *buf, size_t len, int flags);
ssize_t sendto(int sockfd, const void *buf, size_t len, int flags,
               const struct sockaddr *dest_addr, socklen_t addrlen);
ssize_t recvfrom(int sockfd, void *buf, size_t len, int flags,
                 struct sockaddr *src_addr, socklen_t *addrlen);
int shutdown(int sockfd, int how);
int getsockopt(int sockfd, int level, int optname, void *optval, socklen_t *optlen);

#endif
