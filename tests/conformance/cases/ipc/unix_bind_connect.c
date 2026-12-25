/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/wait.h>

int main(void)
{
    int srv;
    int cli;
    int conn;
    struct sockaddr_un addr;
    int status = 0;
    pid_t pid;
    char c = 0;

    srv = socket(AF_UNIX, SOCK_STREAM, 0);
    CONF_CHECK(srv >= 0, "socket AF_UNIX");
    if (srv < 0)
        return conf_finish();
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strcpy(addr.sun_path, "/tmp/conf_unix.sock");
    unlink("/tmp/conf_unix.sock");
    CONF_CHECK(bind(srv, (struct sockaddr *)&addr, sizeof(addr)) == 0, "bind AF_UNIX");
    CONF_CHECK(listen(srv, 4) == 0, "listen AF_UNIX");
    pid = fork();
    if (pid == 0) {
        cli = socket(AF_UNIX, SOCK_STREAM, 0);
        if (cli < 0)
            _exit(1);
        if (connect(cli, (struct sockaddr *)&addr, sizeof(addr)) != 0)
            _exit(2);
        if (send(cli, "Z", 1, 0) != 1)
            _exit(3);
        close(cli);
        _exit(0);
    }
    conn = accept(srv, NULL, NULL);
    CONF_CHECK(conn >= 0, "accept AF_UNIX");
    if (conn >= 0) {
        CONF_CHECK(recv(conn, &c, 1, 0) == 1 && c == 'Z', "server received data");
        close(conn);
    }
    waitpid(pid, &status, 0);
    CONF_CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0, "client exited 0");
    close(srv);
    unlink("/tmp/conf_unix.sock");
    return conf_finish();
}
