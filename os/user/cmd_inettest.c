/* ReUnix project code; not part of original Research Unix V7. */
/*
 * AF_INET loopback (127.0.0.1) SOCK_STREAM & SOCK_DGRAM regression test.
 */

#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void)
{
    int srv, cli, acc;
    int dg_srv, dg_cli;
    struct sockaddr_in sa;
    struct sockaddr_in from;
    socklen_t flen = sizeof(from);
    pid_t pid;
    char buf[32];
    int st = 0;

    srv = socket(AF_INET, SOCK_STREAM, 0);
    if (srv < 0) {
        printf("FAIL inet socket\n");
        return 1;
    }
    memset(&sa, 0, sizeof(sa));
    sa.sin_family = AF_INET;
    sa.sin_port = htons(8080);
    sa.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (bind(srv, (const struct sockaddr *)&sa, sizeof(sa)) < 0 || listen(srv, 4) < 0) {
        printf("FAIL inet bind/listen\n");
        return 1;
    }

    pid = fork();
    if (pid < 0) {
        printf("FAIL inet fork\n");
        return 1;
    }
    if (pid == 0) {
        close(srv);
        cli = socket(AF_INET, SOCK_STREAM, 0);
        if (cli < 0 || connect(cli, (const struct sockaddr *)&sa, sizeof(sa)) < 0)
            _exit(2);
        if (send(cli, "PING_INET", 9, 0) != 9)
            _exit(3);
        memset(buf, 0, sizeof(buf));
        if (recv(cli, buf, sizeof(buf), 0) != 9 || strcmp(buf, "PONG_INET") != 0)
            _exit(4);
        close(cli);
        _exit(0);
    }

    acc = accept(srv, NULL, NULL);
    if (acc < 0) {
        printf("FAIL inet accept\n");
        return 1;
    }
    memset(buf, 0, sizeof(buf));
    if (recv(acc, buf, sizeof(buf), 0) != 9 || strcmp(buf, "PING_INET") != 0) {
        printf("FAIL inet stream recv\n");
        return 1;
    }
    if (send(acc, "PONG_INET", 9, 0) != 9) {
        printf("FAIL inet stream send\n");
        return 1;
    }
    close(acc);
    close(srv);
    if (waitpid(pid, &st, 0) != pid || !WIFEXITED(st) || WEXITSTATUS(st) != 0) {
        printf("FAIL inet child\n");
        return 1;
    }

    dg_srv = socket(AF_INET, SOCK_DGRAM, 0);
    dg_cli = socket(AF_INET, SOCK_DGRAM, 0);
    if (dg_srv < 0 || dg_cli < 0) {
        printf("FAIL inet dgram socket\n");
        return 1;
    }
    sa.sin_port = htons(9090);
    if (bind(dg_srv, (const struct sockaddr *)&sa, sizeof(sa)) < 0) {
        printf("FAIL inet dgram bind\n");
        return 1;
    }
    if (sendto(dg_cli, "DGRAM", 5, 0, (const struct sockaddr *)&sa, sizeof(sa)) != 5) {
        printf("FAIL inet dgram sendto\n");
        return 1;
    }
    memset(buf, 0, sizeof(buf));
    if (recvfrom(dg_srv, buf, sizeof(buf), 0, (struct sockaddr *)&from, &flen) != 5 ||
        strcmp(buf, "DGRAM") != 0) {
        printf("FAIL inet dgram recvfrom\n");
        return 1;
    }
    close(dg_cli);
    close(dg_srv);

    printf("REUNIX_AF_INET_OK\n");
    return 0;
}
