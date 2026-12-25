/* ReUnix project code; not part of original Research Unix V7. */
/* Concurrent processes: pipe round-trip and multi-writer serialization. */

#include "process_util.h"

struct rec {
    int writer;
    int seq;
};

int main(void)
{
    int a[2];
    int b[2];
    int pid;
    int st = 0;
    int i;
    int rc;

    /* Parent <-> child ping-pong over two pipes. */
    if (v7_pipe(a) < 0 || v7_pipe(b) < 0)
        t_fail("pipe");
    pid = v7_fork();
    if (pid < 0)
        t_fail("fork ping-pong");
    if (pid == 0) {
        int value;
        v7_close(a[1]);
        v7_close(b[0]);
        for (;;) {
            int n = v7_read(a[0], &value, sizeof(value));
            if (n == 0)
                break;
            if (n != (int)sizeof(value))
                v7_exit(2);
            value ^= 0x5a5a;
            if (v7_write(b[1], &value, sizeof(value)) != (int)sizeof(value))
                v7_exit(3);
        }
        v7_exit(0);
    }
    v7_close(a[0]);
    v7_close(b[1]);
    for (i = 0; i < 400; i++) {
        int value = i * 7 + 3;
        int reply = 0;
        if (v7_write(a[1], &value, sizeof(value)) != (int)sizeof(value))
            t_fail("pipe write request");
        rc = v7_read(b[0], &reply, sizeof(reply));
        if (rc != (int)sizeof(reply))
            t_fail("pipe read reply");
        if (reply != (value ^ 0x5a5a))
            t_fail("pipe reply corrupted");
    }
    v7_close(a[1]);
    v7_close(b[0]);
    rc = v7_wait(&st);
    if (rc != pid || T_WEXIT(st) != 0)
        t_fail("ping-pong child exit");

    /* Four writers share one pipe; every record must arrive intact. */
    if (v7_pipe(a) < 0)
        t_fail("pipe multi-writer");
    {
        int pids[4];
        int child;
        int counts[4];
        int expect_seq[4];
        struct rec r;
        int total = 0;

        for (child = 0; child < 4; child++) {
            pids[child] = v7_fork();
            if (pids[child] < 0)
                t_fail("fork writer");
            if (pids[child] == 0) {
                v7_close(a[0]);
                for (i = 0; i < 25; i++) {
                    r.writer = child;
                    r.seq = i;
                    if (v7_write(a[1], &r, sizeof(r)) != (int)sizeof(r))
                        v7_exit(4);
                }
                v7_exit(0);
            }
        }
        v7_close(a[1]);
        for (i = 0; i < 4; i++) {
            counts[i] = 0;
            expect_seq[i] = 0;
        }
        while (v7_read(a[0], &r, sizeof(r)) == (int)sizeof(r)) {
            if (r.writer < 0 || r.writer >= 4)
                t_fail("writer id out of range");
            if (r.seq != expect_seq[r.writer])
                t_fail("writer sequence order broken");
            expect_seq[r.writer]++;
            counts[r.writer]++;
            total++;
        }
        if (total != 100)
            t_fail("multi-writer record count");
        for (i = 0; i < 4; i++)
            if (counts[i] != 25)
                t_fail("multi-writer per-child count");
        for (i = 0; i < 4; i++) {
            rc = v7_wait(&st);
            if (rc < 0 || T_WEXIT(st) != 0)
                t_fail("multi-writer child exit");
        }
    }

    t_ok("REUNIX_PROC_PIPE_IPC_OK");
    return 0;
}
