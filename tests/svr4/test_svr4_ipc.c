/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "reunix/svr4_ipc.h"

int main(void)
{
    reunix_ipc_table tbl;
    int srv;
    int cli;
    int acc;
    char buf[32];

    reunix_ipc_init(&tbl);
    srv = reunix_ipc_socket(&tbl);
    assert(srv >= 0);
    assert(reunix_ipc_bind(&tbl, srv, "/tmp/.X11-unix/X0") == REUNIX_IPC_OK);
    assert(reunix_ipc_bind(&tbl, srv, "/tmp/.X11-unix/X0") == REUNIX_IPC_ERR_EADDRINUSE);
    assert(reunix_ipc_listen(&tbl, srv, 4) == REUNIX_IPC_OK);

    cli = reunix_ipc_socket(&tbl);
    assert(cli >= 0);
    assert(reunix_ipc_connect(&tbl, cli, "/tmp/missing") == REUNIX_IPC_ERR_ENOENT);
    assert(reunix_ipc_connect(&tbl, cli, "/tmp/.X11-unix/X0") == REUNIX_IPC_OK);

    acc = reunix_ipc_accept(&tbl, srv);
    assert(acc >= 0);
    assert(reunix_ipc_send(&tbl, cli, "X11-HELLO", 9U) == 9);
    memset(buf, 0, sizeof(buf));
    assert(reunix_ipc_recv(&tbl, acc, buf, sizeof(buf)) == 9);
    assert(strcmp(buf, "X11-HELLO") == 0);

    assert(reunix_ipc_close(&tbl, cli) == REUNIX_IPC_OK);
    assert(reunix_ipc_recv(&tbl, acc, buf, sizeof(buf)) == 0);
    assert(reunix_ipc_close(&tbl, acc) == REUNIX_IPC_OK);
    assert(reunix_ipc_close(&tbl, srv) == REUNIX_IPC_OK);

    printf("svr4-ipc tests passed\n");
    return 0;
}
