/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#ifndef REUNIX_SVR4_IPC_H
#define REUNIX_SVR4_IPC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define REUNIX_IPC_MAX_SOCKETS 32
#define REUNIX_IPC_PATH_MAX 108
#define REUNIX_IPC_BACKLOG_MAX 8
#define REUNIX_IPC_BUF_SIZE 4096

typedef enum reunix_ipc_err {
    REUNIX_IPC_OK = 0,
    REUNIX_IPC_ERR_INVAL = -1,
    REUNIX_IPC_ERR_EMFILE = -2,
    REUNIX_IPC_ERR_EADDRINUSE = -3,
    REUNIX_IPC_ERR_ENOENT = -4,
    REUNIX_IPC_ERR_ECONNREFUSED = -5,
    REUNIX_IPC_ERR_EAGAIN = -6,
    REUNIX_IPC_ERR_EPIPE = -7
} reunix_ipc_err;

typedef struct reunix_ipc_sock {
    bool open;
    bool bound;
    bool listening;
    bool connected;
    bool peer_closed;
    int peer_fd;
    char path[REUNIX_IPC_PATH_MAX];
    int backlog[REUNIX_IPC_BACKLOG_MAX];
    int backlog_count;
    uint8_t rx_buf[REUNIX_IPC_BUF_SIZE];
    size_t rx_head;
    size_t rx_tail;
    size_t rx_count;
} reunix_ipc_sock;

typedef struct reunix_ipc_table {
    reunix_ipc_sock sockets[REUNIX_IPC_MAX_SOCKETS];
} reunix_ipc_table;

void reunix_ipc_init(reunix_ipc_table *tbl);
int reunix_ipc_socket(reunix_ipc_table *tbl);
int reunix_ipc_bind(reunix_ipc_table *tbl, int fd, const char *path);
int reunix_ipc_listen(reunix_ipc_table *tbl, int fd, int backlog);
int reunix_ipc_connect(reunix_ipc_table *tbl, int client_fd, const char *path);
int reunix_ipc_accept(reunix_ipc_table *tbl, int listen_fd);
int reunix_ipc_send(reunix_ipc_table *tbl, int fd, const void *buf, size_t len);
int reunix_ipc_recv(reunix_ipc_table *tbl, int fd, void *buf, size_t len);
int reunix_ipc_close(reunix_ipc_table *tbl, int fd);

#endif
