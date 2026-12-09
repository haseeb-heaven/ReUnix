/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include "reunix/svr4_ipc.h"

#include <stdio.h>
#include <string.h>

static bool valid_fd(const reunix_ipc_table *tbl, int fd)
{
    return tbl != NULL && fd >= 0 && fd < REUNIX_IPC_MAX_SOCKETS &&
           tbl->sockets[fd].open;
}

static int find_bound(const reunix_ipc_table *tbl, const char *path)
{
    int i;

    for (i = 0; i < REUNIX_IPC_MAX_SOCKETS; i++) {
        if (tbl->sockets[i].open && tbl->sockets[i].bound &&
            strcmp(tbl->sockets[i].path, path) == 0) {
            return i;
        }
    }
    return -1;
}

void reunix_ipc_init(reunix_ipc_table *tbl)
{
    if (tbl == NULL)
        return;
    memset(tbl, 0, sizeof(*tbl));
}

int reunix_ipc_socket(reunix_ipc_table *tbl)
{
    int i;

    if (tbl == NULL)
        return REUNIX_IPC_ERR_INVAL;
    for (i = 0; i < REUNIX_IPC_MAX_SOCKETS; i++) {
        if (!tbl->sockets[i].open) {
            memset(&tbl->sockets[i], 0, sizeof(tbl->sockets[i]));
            tbl->sockets[i].open = true;
            tbl->sockets[i].peer_fd = -1;
            return i;
        }
    }
    return REUNIX_IPC_ERR_EMFILE;
}

int reunix_ipc_bind(reunix_ipc_table *tbl, int fd, const char *path)
{
    if (!valid_fd(tbl, fd) || path == NULL || path[0] == '\0' ||
        strlen(path) >= REUNIX_IPC_PATH_MAX) {
        return REUNIX_IPC_ERR_INVAL;
    }
    if (tbl->sockets[fd].bound || find_bound(tbl, path) >= 0)
        return REUNIX_IPC_ERR_EADDRINUSE;

    (void)snprintf(tbl->sockets[fd].path, REUNIX_IPC_PATH_MAX, "%s", path);
    tbl->sockets[fd].bound = true;
    return REUNIX_IPC_OK;
}

int reunix_ipc_listen(reunix_ipc_table *tbl, int fd, int backlog)
{
    if (!valid_fd(tbl, fd) || !tbl->sockets[fd].bound || backlog <= 0)
        return REUNIX_IPC_ERR_INVAL;
    tbl->sockets[fd].listening = true;
    return REUNIX_IPC_OK;
}

int reunix_ipc_connect(reunix_ipc_table *tbl, int client_fd, const char *path)
{
    int listen_fd;
    int server_fd;

    if (!valid_fd(tbl, client_fd) || path == NULL || path[0] == '\0')
        return REUNIX_IPC_ERR_INVAL;
    listen_fd = find_bound(tbl, path);
    if (listen_fd < 0)
        return REUNIX_IPC_ERR_ENOENT;
    if (!tbl->sockets[listen_fd].listening ||
        tbl->sockets[listen_fd].backlog_count >= REUNIX_IPC_BACKLOG_MAX) {
        return REUNIX_IPC_ERR_ECONNREFUSED;
    }

    server_fd = reunix_ipc_socket(tbl);
    if (server_fd < 0)
        return server_fd;

    tbl->sockets[client_fd].connected = true;
    tbl->sockets[client_fd].peer_fd = server_fd;
    tbl->sockets[server_fd].connected = true;
    tbl->sockets[server_fd].peer_fd = client_fd;

    tbl->sockets[listen_fd].backlog[tbl->sockets[listen_fd].backlog_count++] = server_fd;
    return REUNIX_IPC_OK;
}

int reunix_ipc_accept(reunix_ipc_table *tbl, int listen_fd)
{
    int i;
    int accepted;
    reunix_ipc_sock *l;

    if (!valid_fd(tbl, listen_fd) || !tbl->sockets[listen_fd].listening)
        return REUNIX_IPC_ERR_INVAL;
    l = &tbl->sockets[listen_fd];
    if (l->backlog_count <= 0)
        return REUNIX_IPC_ERR_EAGAIN;

    accepted = l->backlog[0];
    for (i = 1; i < l->backlog_count; i++)
        l->backlog[i - 1] = l->backlog[i];
    l->backlog_count--;
    return accepted;
}

int reunix_ipc_send(reunix_ipc_table *tbl, int fd, const void *buf, size_t len)
{
    reunix_ipc_sock *s;
    reunix_ipc_sock *peer;
    const uint8_t *src = (const uint8_t *)buf;
    size_t sent = 0U;

    if (!valid_fd(tbl, fd) || buf == NULL)
        return REUNIX_IPC_ERR_INVAL;
    s = &tbl->sockets[fd];
    if (!s->connected || s->peer_fd < 0 || !valid_fd(tbl, s->peer_fd))
        return REUNIX_IPC_ERR_EPIPE;
    peer = &tbl->sockets[s->peer_fd];

    while (sent < len && peer->rx_count < REUNIX_IPC_BUF_SIZE) {
        peer->rx_buf[peer->rx_tail] = src[sent++];
        peer->rx_tail = (peer->rx_tail + 1U) % REUNIX_IPC_BUF_SIZE;
        peer->rx_count++;
    }
    if (sent == 0U && len > 0U)
        return REUNIX_IPC_ERR_EAGAIN;
    return (int)sent;
}

int reunix_ipc_recv(reunix_ipc_table *tbl, int fd, void *buf, size_t len)
{
    reunix_ipc_sock *s;
    uint8_t *dst = (uint8_t *)buf;
    size_t got = 0U;

    if (!valid_fd(tbl, fd) || buf == NULL)
        return REUNIX_IPC_ERR_INVAL;
    s = &tbl->sockets[fd];
    if (s->rx_count == 0U)
        return s->peer_closed ? 0 : REUNIX_IPC_ERR_EAGAIN;

    while (got < len && s->rx_count > 0U) {
        dst[got++] = s->rx_buf[s->rx_head];
        s->rx_head = (s->rx_head + 1U) % REUNIX_IPC_BUF_SIZE;
        s->rx_count--;
    }
    return (int)got;
}

int reunix_ipc_close(reunix_ipc_table *tbl, int fd)
{
    int peer;

    if (!valid_fd(tbl, fd))
        return REUNIX_IPC_ERR_INVAL;
    peer = tbl->sockets[fd].peer_fd;
    if (peer >= 0 && valid_fd(tbl, peer)) {
        tbl->sockets[peer].peer_closed = true;
        tbl->sockets[peer].peer_fd = -1;
    }
    memset(&tbl->sockets[fd], 0, sizeof(tbl->sockets[fd]));
    tbl->sockets[fd].peer_fd = -1;
    return REUNIX_IPC_OK;
}
