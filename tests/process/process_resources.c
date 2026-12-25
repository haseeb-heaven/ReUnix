/* ReUnix project code; not part of original Research Unix V7. */
/* Resource release on exit/exec and zombie cleanup. */

#include "process_util.h"

#define MAP_PAGES 96
#define MAP_BYTES (MAP_PAGES * 4096)

static uint32_t map_anon(void)
{
    struct v7_mmap_req req;
    req.addr = 0;
    req.len = MAP_BYTES;
    req.prot = V7_PROT_READ | V7_PROT_WRITE;
    req.flags = V7_MAP_PRIVATE | V7_MAP_ANON;
    req.fd = -1;
    req.offset = 0;
    return v7_mmap_raw(&req);
}

static void map_and_exit(void)
{
    int i;
    for (i = 0; i < 6; i++) {
        uint32_t addr = map_anon();
        volatile unsigned char *p;
        if (addr == 0xffffffffU)
            v7_exit(2);
        p = (volatile unsigned char *)addr;
        if (p[0] != 0 || p[MAP_BYTES - 1] != 0)
            v7_exit(3);
        p[0] = (unsigned char)(i + 1);
        p[MAP_BYTES - 1] = (unsigned char)(i + 2);
    }
    v7_exit(0);
}

int main(void)
{
    int i;
    int pid;
    int st = 0;
    int rc;

    /* Open-file table is released when a child exits without closing. */
    for (i = 0; i < 12; i++) {
        pid = v7_fork();
        if (pid < 0)
            t_fail("fork fd cleanup");
        if (pid == 0) {
            int j;
            for (j = 0; j < 16; j++) {
                int fd = v7_open("/etc/motd", V7_O_RDONLY);
                if (fd < 0)
                    v7_exit(1);
            }
            v7_exit(0);
        }
        rc = v7_wait(&st);
        if (rc != pid || T_WEXIT(st) != 0)
            t_fail("child fd cleanup iteration");
    }
    {
        int fds[16];
        for (i = 0; i < 16; i++) {
            fds[i] = v7_open("/etc/motd", V7_O_RDONLY);
            if (fds[i] < 0)
                t_fail("file table leaked after child exits");
        }
        for (i = 0; i < 16; i++)
            v7_close(fds[i]);
    }

    /* VMAs and backing pages are freed on exit. */
    for (i = 0; i < 8; i++) {
        pid = v7_fork();
        if (pid < 0)
            t_fail("fork mmap exit cleanup");
        if (pid == 0)
            map_and_exit();
        rc = v7_wait(&st);
        if (rc != pid || T_WEXIT(st) != 0)
            t_fail("mmap exit cleanup iteration");
    }

    /* VMAs and backing pages are freed on exec. */
    for (i = 0; i < 8; i++) {
        pid = v7_fork();
        if (pid < 0)
            t_fail("fork mmap exec cleanup");
        if (pid == 0) {
            char *const av[] = { "phaout", "exit7", NULL };
            char *const ev[] = { NULL };
            int j;
            for (j = 0; j < 6; j++) {
                uint32_t addr = map_anon();
                if (addr == 0xffffffffU)
                    v7_exit(2);
                ((volatile unsigned char *)addr)[0] = 0x5a;
            }
            v7_execve("/bin/phaout", av, ev);
            v7_exit(3);
        }
        rc = v7_wait(&st);
        if (rc != pid || T_WEXIT(st) != 7)
            t_fail("mmap exec cleanup iteration");
    }

    /* Parent can still map memory afterwards. */
    {
        uint32_t addr = map_anon();
        if (addr == 0xffffffffU)
            t_fail("mmap after child cleanup");
        ((volatile unsigned char *)addr)[0] = 0x33;
        if (v7_munmap(addr, MAP_BYTES) < 0)
            t_fail("munmap after child cleanup");
    }

    /* PTY slave closed by child exit delivers EOF to the master. */
    {
        int ready[2];
        int master = v7_open("/dev/ptym0", V7_O_RDWR);
        char buf[8];
        char sync_byte = 0;
        if (master < 0)
            t_fail("open pty master");
        if (v7_pipe(ready) < 0)
            t_fail("pipe for pty sync");
        pid = v7_fork();
        if (pid < 0)
            t_fail("fork pty");
        if (pid == 0) {
            int slave;
            v7_close(ready[0]);
            slave = v7_open("/dev/ptys0", V7_O_RDWR);
            if (slave < 0)
                v7_exit(1);
            v7_write(ready[1], "R", 1);
            if (v7_write(slave, "PTY", 3) != 3)
                v7_exit(2);
            v7_exit(0); /* exit must close the slave */
        }
        v7_close(ready[1]);
        if (v7_read(ready[0], &sync_byte, 1) != 1)
            t_fail("pty child readiness");
        v7_close(ready[0]);
        rc = v7_read(master, buf, sizeof(buf));
        if (rc != 3 || buf[0] != 'P' || buf[1] != 'T' || buf[2] != 'Y') {
            int cst = 0;
            int cpid = v7_wait(&cst);
            t_write(2, "pty rc=");
            t_print_int(2, rc);
            t_write(2, " child=");
            t_print_int(2, cpid);
            t_write(2, " cstatus=");
            t_print_int(2, cst);
            t_write(2, " errno=");
            t_print_int(2, v7_errno);
            t_write(2, "\n");
            t_fail("pty data");
        }
        rc = v7_read(master, buf, sizeof(buf));
        if (rc != 0)
            t_fail("pty master did not see EOF after slave exit");
        rc = v7_wait(&st);
        if (rc != pid || T_WEXIT(st) != 0)
            t_fail("pty child status");
        v7_close(master);
        master = v7_open("/dev/ptym0", V7_O_RDWR);
        if (master < 0)
            t_fail("pty reopen after cleanup");
        v7_close(master);
    }

    /* Pipe EOF after writer process exits. */
    {
        int p[2];
        char c;
        if (v7_pipe(p) < 0)
            t_fail("pipe cleanup");
        pid = v7_fork();
        if (pid < 0)
            t_fail("fork pipe cleanup");
        if (pid == 0) {
            v7_close(p[0]);
            v7_write(p[1], "Z", 1);
            v7_exit(0); /* exit closes write end */
        }
        v7_close(p[1]);
        rc = v7_read(p[0], &c, 1);
        if (rc != 1 || c != 'Z')
            t_fail("pipe data before exit");
        rc = v7_read(p[0], &c, 1);
        if (rc != 0)
            t_fail("pipe did not reach EOF after writer exit");
        v7_close(p[0]);
        v7_wait(&st);
    }

    /* Zombie visible in SZOMB state until wait, then slot cleared. */
    {
        struct reunix_proc_table before;
        struct reunix_proc_table table;
        const struct reunix_proc_entry *e;
        int tries;

        t_get_procs(&before);
        pid = v7_fork();
        if (pid < 0)
            t_fail("fork zombie test");
        if (pid == 0)
            v7_exit(5);
        e = NULL;
        for (tries = 0; tries < 2000; tries++) {
            t_get_procs(&table);
            e = t_find_proc(&table, pid);
            if (e != NULL && e->state == T_PROC_SZOMB)
                break;
        }
        if (e == NULL || e->state != T_PROC_SZOMB || e->ppid != v7_getpid())
            t_fail("zombie not visible in process table");
        rc = v7_wait(&st);
        if (rc != pid || T_WEXIT(st) != 5)
            t_fail("zombie wait status");
        t_get_procs(&table);
        if (t_find_proc(&table, pid) != NULL)
            t_fail("zombie slot not cleared after wait");
    }

    /* Repeated fork/exit/wait does not leak process slots. */
    {
        struct reunix_proc_table before;
        struct reunix_proc_table after;
        t_get_procs(&before);
        for (i = 0; i < 60; i++) {
            pid = v7_fork();
            if (pid < 0)
                t_fail("fork loop slot leak");
            if (pid == 0)
                v7_exit(i & 0x7f);
            rc = v7_wait(&st);
            if (rc != pid)
                t_fail("wait loop");
        }
        t_get_procs(&after);
        if (after.count != before.count)
            t_fail("process table count changed after reaped loop");
    }

    t_ok("REUNIX_PROC_RESOURCES_OK");
    return 0;
}
