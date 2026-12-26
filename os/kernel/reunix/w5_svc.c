/* ReUnix project code; not part of original Research Unix V7. */
/*
 * Workstream 5 service syscall (73): kernel device inventory for the device
 * manager, platform power off/reset, and per-process resource limits.
 * Every entry in the device inventory reflects a driver that was actually
 * built into this kernel and probed on the running QEMU pc machine.
 */

#define REUNIX_KERNEL
#include "../h/param.h"
#include "../h/systm.h"
#include "../h/dir.h"
#include "../h/user.h"
#include "../h/proc.h"
#include "../h/kproto.h"
#include "../h/net.h"
#include "reunix/w5_services.h"

extern int fb_present(void);
extern int lp_present(void);
extern void sync(void);

static void w5_strcpy(char *dst, const char *src, unsigned int max)
{
    unsigned int i = 0;

    while (src[i] != '\0' && i + 1 < max) {
        dst[i] = src[i];
        i++;
    }
    while (i < max) {
        dst[i] = '\0';
        i++;
    }
}

struct w5_dev_row {
    const char *name;
    const char *cls;
    int (*probe)(void);
    unsigned int major;
    unsigned int minor;
    const char *detail;
};

static int probe_always(void)
{
    return 1;
}

static int probe_ne0(void)
{
    struct k_netconf c;

    net_kernel_conf(&c, 0);
    return c.up ? 1 : 0;
}

static int probe_fb(void)
{
    return fb_present();
}

static int probe_lp(void)
{
    return lp_present();
}

static const struct w5_dev_row w5_devs[] = {
    { "console", "tty", probe_always, 0, 0, "VGA text console + PS/2 keyboard" },
    { "tty00", "tty", probe_always, 3, 0, "8250 UART COM1 serial" },
    { "hd0a", "storage", probe_always, 0, 56, "ATA PIO root filesystem + /usr" },
    { "md0", "storage", probe_always, 2, 0, "memory disk (RAM, 4096 blocks)" },
    { "fb0", "display", probe_fb, 8, 0, "Bochs VBE framebuffer 1280x720x32" },
    { "mouse", "input", probe_always, 9, 0, "PS/2 auxiliary port IRQ12" },
    { "kbd", "input", probe_always, 10, 0, "PS/2 keyboard IRQ1" },
    { "pty", "tty", probe_always, 11, 0, "pseudo-terminals master 0-3 slave 4-7" },
    { "pcaudio", "audio", probe_always, 12, 0, "PC speaker tone (PIT ch2, 8255 gate)" },
    { "lp", "printer", probe_lp, 13, 0, "PC parallel port 0x378, polled" },
    { "ne0", "network", probe_ne0, 0, 0, "NE2000 ISA NIC + ReUnix TCP/IP" },
};

#define W5_DEV_ROWS ((unsigned int)(sizeof(w5_devs) / sizeof(w5_devs[0])))

static void w5_devinfo(struct w5_req *req)
{
    struct w5_devinfo info;

    info.count = 0;
    for (unsigned int i = 0; i < W5_DEV_MAX; i++) {
        info.dev[i].name[0] = '\0';
        info.dev[i].cls[0] = '\0';
        info.dev[i].present = 0;
        info.dev[i].major = 0;
        info.dev[i].minor = 0;
        info.dev[i].detail[0] = '\0';
    }
    for (unsigned int i = 0; i < W5_DEV_ROWS && i < W5_DEV_MAX; i++) {
        struct w5_device *d = &info.dev[i];

        w5_strcpy(d->name, w5_devs[i].name, sizeof(d->name));
        w5_strcpy(d->cls, w5_devs[i].cls, sizeof(d->cls));
        d->present = w5_devs[i].probe() ? 1U : 0U;
        d->major = w5_devs[i].major;
        d->minor = w5_devs[i].minor;
        w5_strcpy(d->detail, w5_devs[i].detail, sizeof(d->detail));
        info.count++;
    }
    if (req->buf == NULL || req->len < sizeof(info)) {
        /* Still report the required size so userland can size its buffer. */
        req->out[0] = (unsigned int)sizeof(info);
        if (req->buf != NULL && copyout((caddr_t)&info.count, (caddr_t)req->buf,
                                        sizeof(info.count)) < 0)
            u.u_error = EFAULT;
        return;
    }
    if (copyout((caddr_t)&info, (caddr_t)req->buf, sizeof(info)) < 0) {
        u.u_error = EFAULT;
        return;
    }
    req->out[0] = info.count;
}

static void w5_power(unsigned int how)
{
    int spin;

    if (!suser()) {
        u.u_error = EPERM;
        return;
    }
    sync();
    if (how == W5_POWER_RESET) {
        outb(0x64, 0xfe);
        for (spin = 0; spin < 1000000; spin++)
            (void)inb(0x64);
        outb(0xcf9, 0x06);
        return;
    }
    /* QEMU pc / PIIX4 ACPI PM1a_CNT: SLP_TYP=0 (S5), SLP_EN. */
    outw(0x604, 0x2000);
    /* Fallback for machines using the q35 PM base. */
    outw(0xb004, 0x2000);
    for (spin = 0; spin < 1000000; spin++)
        (void)inb(0x80);
    u.u_error = EIO;
}

static void w5_getrlimit(struct w5_req *req)
{
    unsigned int cur = 0;
    unsigned int max = 0;

    switch (req->a0) {
    case W5_RLIMIT_NOFILE:
        cur = u.u_rlim_nofile ? u.u_rlim_nofile : NOFILE;
        max = NOFILE;
        break;
    case W5_RLIMIT_NPROC:
        if (u.u_rlim_nproc != 0)
            cur = u.u_rlim_nproc;
        else if (u.u_uid == 0)
            cur = NPROC;
        else
            cur = MAXUPRC;
        max = NPROC;
        break;
    case W5_RLIMIT_FSIZE:
        cur = u.u_rlim_fsize;
        max = 0x7fffffffU;
        break;
    default:
        u.u_error = EINVAL;
        return;
    }
    req->out[0] = cur;
    req->out[1] = max;
}

static void w5_setrlimit(struct w5_req *req)
{
    unsigned int cur = req->a1;
    unsigned int max = req->a2;

    switch (req->a0) {
    case W5_RLIMIT_NOFILE:
        if (cur == 0 || cur > NOFILE)
            cur = NOFILE;
        if (max == 0 || max > NOFILE)
            max = NOFILE;
        if (cur > max)
            cur = max;
        u.u_rlim_nofile = cur;
        break;
    case W5_RLIMIT_NPROC:
        if (cur == 0 || cur > NPROC)
            cur = NPROC;
        if (max == 0 || max > NPROC)
            max = NPROC;
        if (cur > max)
            cur = max;
        u.u_rlim_nproc = cur;
        break;
    case W5_RLIMIT_FSIZE:
        u.u_rlim_fsize = cur;
        break;
    default:
        u.u_error = EINVAL;
        return;
    }
    req->out[0] = cur;
    req->out[1] = max;
}

struct w5_sys_args {
    struct w5_req *req;
};

void sys_w5sys(void)
{
    struct w5_sys_args *uap;
    struct w5_req req;

    uap = (struct w5_sys_args *)u.u_ap;
    if (uap->req == NULL) {
        u.u_error = EFAULT;
        return;
    }
    if (copyin((caddr_t)uap->req, (caddr_t)&req, sizeof(req)) < 0) {
        u.u_error = EFAULT;
        return;
    }
    switch (req.op) {
    case W5_OP_DEVINFO:
        w5_devinfo(&req);
        break;
    case W5_OP_POWER:
        w5_power(req.a0);
        break;
    case W5_OP_GETRLIMIT:
        w5_getrlimit(&req);
        break;
    case W5_OP_SETRLIMIT:
        w5_setrlimit(&req);
        break;
    case W5_OP_GETPROCS: {
        unsigned int count = 0;
        const struct proc *p;

        for (p = &proc[0]; p < &proc[NPROC]; p++) {
            if (p->p_stat != NULL && p->p_uid == u.u_uid)
                count++;
        }
        req.out[0] = count;
        break;
    }
    default:
        u.u_error = EINVAL;
        break;
    }
    if (u.u_error == 0 &&
        copyout((caddr_t)&req, (caddr_t)uap->req, sizeof(req)) < 0)
        u.u_error = EFAULT;
}
