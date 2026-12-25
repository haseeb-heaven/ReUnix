/* ReUnix project code; not part of original AT&T Unix. */
#include "../conf_test.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/wait.h>

int main(void)
{
    int srv;
    int conn;
    struct sockaddr_in addr;
    socklen_t alen = sizeof(addr);
    int status = 0;
    pid_t pid;
    char c = 0;

    srv = socket(AF_INET, SOCK_STREAM, 0);
    CONF_CHECK(srv >= 0, "AF_INET SOCK_STREAM socket");
    if (srv < 0)
        return conf_finish();
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(4321);
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    CONF_CHECK(bind(srv, (struct sockaddr *)&addr, sizeof(addr)) == 0, "bind loopback");
    CONF_CHECK(listen(srv, 4) == 0, "listen");
    pid = fork();
    if (pid == 0) {
        int cli = socket(AF_INET, SOCK_STREAM, 0);
        if (cli < 0)
            _exit(1);
        if (connect(cli, (struct sockaddr *)&addr, sizeof(addr)) != 0)
            _exit(2);
        if (send(cli, "T", 1, 0) != 1)
            _exit(3);
        close(cli);
        _exit(0);
    }
    conn = accept(srv, (struct sockaddr *)&addr, &alen);
    CONF_CHECK(conn >= 0, "accept loopback");
    if (conn >= 0) {
        CONF_CHECK(recv(conn, &c, 1, 0) == 1 && c == 'T', "received over TCP loopback");
        close(conn);
    }
    waitpid(pid, &status, 0);
    CONF_CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0, "client exited 0");
    close(srv);
    return conf_finish();
}
