/* ReUnix project code; not part of original Research Unix V7.
 * Host-side QEMU monitor driver used by the QEMU test scripts.
 *
 * Two modes are supported:
 *   v7mon <monitor-socket> <script-file>  scripted desktop input (W6 desktop)
 *   v7mon <monitor-port> <command...>     one human-monitor command by telnet
 */

#define _POSIX_C_SOURCE 200809L

#include <arpa/inet.h>
#include <netinet/in.h>
#include <poll.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

static void sleep_ms(int ms)
{
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

static int monitor_send(int fd, const char *command)
{
    char buffer[512];
    int length = snprintf(buffer, sizeof(buffer), "%s\n", command);
    ssize_t ignored;
    char response[4096];
    char accum[8192];
    size_t used = 0;

    ignored = write(fd, buffer, (size_t)length);
    (void)ignored;
    {
        bool done = false;

        while (!done) {
            struct timeval tv;
            fd_set readfds;
            ssize_t got;
            const char *prompt;

            tv.tv_sec = 2;
            tv.tv_usec = 0;
            FD_ZERO(&readfds);
            FD_SET(fd, &readfds);
            if (select(fd + 1, &readfds, NULL, NULL, &tv) <= 0) {
                done = true;
                continue;
            }
            got = read(fd, response, sizeof(response) - 1);
            if (got <= 0 || used + (size_t)got >= sizeof(accum) - 1) {
                done = true;
                continue;
            }
            memcpy(accum + used, response, (size_t)got);
            used += (size_t)got;
            accum[used] = '\0';
            prompt = strstr(accum, "(qemu)");
            if (prompt != NULL && (prompt + 6 < accum + used || used > 6)) {
                done = true;
            }
        }
    }
    return 0;
}

static const char *sendkey_name(char ch, char *buffer, size_t capacity)
{
    if (ch >= 'a' && ch <= 'z') {
        snprintf(buffer, capacity, "%c", ch);
    } else if (ch >= 'A' && ch <= 'Z') {
        char lower = (char)(ch - 'A' + 'a');
        snprintf(buffer, capacity, "shift-%c", lower);
    } else if (ch >= '0' && ch <= '9') {
        snprintf(buffer, capacity, "%c", ch);
    } else if (ch == ' ') {
        snprintf(buffer, capacity, "spc");
    } else if (ch == '\n') {
        snprintf(buffer, capacity, "ret");
    } else if (ch == '/') {
        snprintf(buffer, capacity, "slash");
    } else if (ch == '.') {
        snprintf(buffer, capacity, "dot");
    } else if (ch == '-') {
        snprintf(buffer, capacity, "minus");
    } else if (ch == '_') {
        snprintf(buffer, capacity, "shift-minus");
    } else if (ch == ':') {
        snprintf(buffer, capacity, "shift-semicolon");
    } else if (ch == '>') {
        snprintf(buffer, capacity, "shift-dot");
    } else if (ch == '<') {
        snprintf(buffer, capacity, "shift-comma");
    } else if (ch == '=') {
        snprintf(buffer, capacity, "equal");
    } else if (ch == '&') {
        snprintf(buffer, capacity, "shift-7");
    } else if (ch == '\'') {
        snprintf(buffer, capacity, "apostrophe");
    } else if (ch == ';') {
        snprintf(buffer, capacity, "semicolon");
    } else if (ch == ',') {
        snprintf(buffer, capacity, "comma");
    } else {
        return NULL;
    }
    return buffer;
}

static void script_key(int fd, const char *argument)
{
    char command[512];

    snprintf(command, sizeof(command), "sendkey %s", argument);
    monitor_send(fd, command);
    sleep_ms(120);
}

static void script_type(int fd, const char *argument)
{
    char command[512];

    for (const char *cursor = argument; *cursor != '\0'; cursor++) {
        char key_buffer[32];
        const char *key = sendkey_name(*cursor, key_buffer, sizeof(key_buffer));

        if (key != NULL) {
            snprintf(command, sizeof(command), "sendkey %s", key);
            monitor_send(fd, command);
            sleep_ms(30);
        }
    }
}

static void script_move(int fd, const char *argument)
{
    int dx = 0;
    int dy = 0;
    char command[512];

    if (sscanf(argument, "%d %d", &dx, &dy) == 2) {
        snprintf(command, sizeof(command), "mouse_move %d %d", dx, dy);
        monitor_send(fd, command);
        sleep_ms(120);
    }
}

static void script_click(int fd, const char *argument)
{
    int x = 0;
    int y = 0;
    char command[512];

    if (sscanf(argument, "%d %d", &x, &y) != 2) {
        return;
    }
    monitor_send(fd, "mouse_move -2000 -2000");
    sleep_ms(120);
    snprintf(command, sizeof(command), "mouse_move %d %d", x, y);
    monitor_send(fd, command);
    sleep_ms(120);
    monitor_send(fd, "mouse_button 1");
    sleep_ms(120);
    monitor_send(fd, "mouse_button 0");
    sleep_ms(160);
}

static void script_button(int fd, const char *argument)
{
    char command[512];

    snprintf(command, sizeof(command), "mouse_button %d", atoi(argument));
    monitor_send(fd, command);
    sleep_ms(120);
}

static void script_shot(int fd, const char *argument)
{
    char command[512];

    snprintf(command, sizeof(command), "screendump %s", argument);
    monitor_send(fd, command);
    sleep_ms(300);
}

static bool run_script_line(int fd, const char *line)
{
    if (strncmp(line, "wait ", 5) == 0) {
        sleep_ms(atoi(line + 5));
    } else if (strncmp(line, "key ", 4) == 0) {
        script_key(fd, line + 4);
    } else if (strncmp(line, "type ", 5) == 0) {
        script_type(fd, line + 5);
    } else if (strncmp(line, "move ", 5) == 0) {
        script_move(fd, line + 5);
    } else if (strncmp(line, "click ", 6) == 0) {
        script_click(fd, line + 6);
    } else if (strncmp(line, "button ", 7) == 0) {
        script_button(fd, line + 7);
    } else if (strncmp(line, "shot ", 5) == 0) {
        script_shot(fd, line + 5);
    } else if (strncmp(line, "raw ", 4) == 0) {
        monitor_send(fd, line + 4);
        sleep_ms(120);
    } else {
        return false;
    }
    return true;
}

static int run_script_driver(const char *socket_path, const char *script_path)
{
    int fd;
    struct sockaddr_un address;
    FILE *script;
    char line[512];

    fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("socket");
        return 1;
    }
    memset(&address, 0, sizeof(address));
    address.sun_family = AF_UNIX;
    snprintf(address.sun_path, sizeof(address.sun_path), "%s", socket_path);
    if (connect(fd, (struct sockaddr *)&address, sizeof(address)) != 0) {
        perror("connect");
        close(fd);
        return 1;
    }
    sleep_ms(200);
    script = fopen(script_path, "r");
    if (script == NULL) {
        perror("script");
        close(fd);
        return 1;
    }
    while (fgets(line, sizeof(line), script) != NULL) {
        size_t length = strlen(line);

        while (length > 0 && (line[length - 1] == '\n' || line[length - 1] == '\r')) {
            line[--length] = '\0';
        }
        if (length == 0 || line[0] == '#') {
            continue;
        }
        if (!run_script_line(fd, line)) {
            fprintf(stderr, "v7mon: unknown directive: %s\n", line);
        }
    }
    fclose(script);
    close(fd);
    return 0;
}

static int run_command_client(int argc, char **argv)
{
    int port;
    int fd;
    struct sockaddr_in addr;
    char cmd[512];
    char buf[1024];
    size_t len = 0;
    int waited = 0;

    if (argc < 3) {
        fprintf(stderr, "usage: %s <monitor-port> <command...>\n", argv[0]);
        return 2;
    }
    port = atoi(argv[1]);
    for (int i = 2; i < argc; i++) {
        size_t n = strlen(argv[i]);
        if (len + n + 2 >= sizeof(cmd))
            break;
        if (len > 0)
            cmd[len++] = ' ';
        memcpy(cmd + len, argv[i], n);
        len += n;
    }
    cmd[len++] = '\n';
    cmd[len] = '\0';

    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        fprintf(stderr, "v7mon: socket failed\n");
        return 1;
    }
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons((uint16_t)port);
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (connect(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        close(fd);
        fprintf(stderr, "v7mon: connect to monitor port %d failed\n", port);
        return 1;
    }
    {
        struct pollfd pfd;
        pfd.fd = fd;
        pfd.events = POLLIN;
        pfd.revents = 0;
        if (poll(&pfd, 1, 1000) > 0)
            (void)recv(fd, buf, sizeof(buf), 0);
    }
    if (send(fd, cmd, len, 0) < 0) {
        close(fd);
        fprintf(stderr, "v7mon: send failed\n");
        return 1;
    }
    {
        int done = 0;
        while (!done && waited < 3000) {
            struct pollfd pfd;
            ssize_t n;
            pfd.fd = fd;
            pfd.events = POLLIN;
            pfd.revents = 0;
            if (poll(&pfd, 1, 200) <= 0) {
                waited += 200;
                continue;
            }
            n = recv(fd, buf, sizeof(buf) - 1U, 0);
            if (n <= 0) {
                done = 1;
            } else {
                buf[n] = '\0';
                fputs(buf, stdout);
                waited += 50;
                if (strstr(buf, "screendump") != NULL)
                    done = 1;
            }
        }
    }
    close(fd);
    return 0;
}

int main(int argc, char **argv)
{
    if (argc >= 2) {
        bool numeric = true;

        for (const char *cursor = argv[1]; *cursor != '\0'; cursor++) {
            if (*cursor < '0' || *cursor > '9') {
                numeric = false;
                break;
            }
        }
        if (!numeric && argc >= 3)
            return run_script_driver(argv[1], argv[2]);
    }
    return run_command_client(argc, argv);
}
