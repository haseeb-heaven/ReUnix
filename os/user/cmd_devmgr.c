/* ReUnix project code; not part of original Research Unix V7. */
/*
 * /usr/bin/devmgr - boot-time device discovery and /dev node management.
 * The kernel inventory comes from syscall 73 (W5_OP_DEVINFO) and reflects the
 * drivers actually probed on the running machine.
 *   devmgr list      print every kernel device and whether it is present
 *   devmgr sync      create missing /dev nodes for present devices
 *   devmgr status    print summary line
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "v7_sys.h"
#include "reunix/w5_services.h"

#define DEVMGR_NODE_CAP 8

static int fetch(struct w5_devinfo *info)
{
    struct w5_req req;

    memset(info, 0, sizeof(*info));
    memset(&req, 0, sizeof(req));
    req.op = W5_OP_DEVINFO;
    req.buf = info;
    req.len = (unsigned int)sizeof(*info);
    if (v7_w5sys(&req) < 0) {
        printf("devmgr: kernel device query failed (errno %d)\n", v7_errno);
        return -1;
    }
    return 0;
}

static int node_mode(unsigned int major)
{
    if (major == 9 || major == 10)
        return 020444; /* mouse, kbd: readable character devices */
    return 020666;
}

static int sync_nodes(const struct w5_devinfo *info)
{
    int created = 0;
    int existing = 0;
    int skipped = 0;
    unsigned int i;

    for (i = 0; i < info->count; i++) {
        const struct w5_device *d = &info->dev[i];
        char path[32];
        struct v7_stat st;

        if (!d->present) {
            skipped++;
            continue;
        }
        if (d->major < 8 || d->major > 13) {
            skipped++;
            continue;
        }
        snprintf(path, sizeof(path), "/dev/%s", d->name);
        if (v7_stat(path, &st) == 0) {
            existing++;
            continue;
        }
        if (v7_mknod(path, node_mode(d->major), (int)((d->major << 8) | d->minor)) < 0) {
            printf("DEVMGR_NODE_FAIL %s errno=%d\n", path, v7_errno);
            continue;
        }
        printf("DEVMGR_NODE_CREATED %s major=%u minor=%u\n", path, d->major, d->minor);
        created++;
    }
    printf("DEVMGR_SYNCED created=%d existing=%d skipped=%d\n", created, existing, skipped);
    return 0;
}

static int list_devs(const struct w5_devinfo *info)
{
    unsigned int i;
    unsigned int present = 0;

    for (i = 0; i < info->count; i++) {
        const struct w5_device *d = &info->dev[i];
        printf("DEV %-8s %-8s %s major=%u minor=%u %s\n",
               d->name, d->cls, d->present ? "present" : "absent",
               d->major, d->minor, d->detail);
        if (d->present)
            present++;
    }
    printf("DEVMGR_STATUS total=%u present=%u absent=%u\n",
           info->count, present, info->count - present);
    return 0;
}

int main(int argc, char **argv)
{
    struct w5_devinfo info;

    if (fetch(&info) < 0)
        return 1;
    if (argc < 2 || strcmp(argv[1], "list") == 0)
        return list_devs(&info);
    if (strcmp(argv[1], "status") == 0) {
        unsigned int i, present = 0;
        for (i = 0; i < info.count; i++)
            if (info.dev[i].present)
                present++;
        printf("DEVMGR_STATUS total=%u present=%u absent=%u\n",
               info.count, present, info.count - present);
        return 0;
    }
    if (strcmp(argv[1], "sync") == 0)
        return sync_nodes(&info);
    printf("usage: devmgr <list|sync|status>\n");
    return 1;
}
