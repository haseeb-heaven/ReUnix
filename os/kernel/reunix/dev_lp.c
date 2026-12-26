/* ReUnix project code; not part of original Research Unix V7. */
/*
 * Polled PC parallel printer driver (/dev/lp, char major 13).
 * Sends bytes to the standard LPT1 data port 0x378 with manual strobe on
 * control port 0x37a and busy-polling on status port 0x379. On QEMU the
 * pc machine's parallel port with `-parallel file:<path>` is the backend;
 * with no backend the port floats at 0xff and the device reports absent.
 */

#define REUNIX_KERNEL
#include "../h/param.h"
#include "../h/systm.h"
#include "../h/dir.h"
#include "../h/user.h"
#include "reunix/w5_services.h"

#define LP_DATA    0x378
#define LP_STATUS  0x379
#define LP_CONTROL 0x37a

#define LP_STATUS_NOTBUSY 0x80
#define LP_STATUS_ERROR   0x08
#define LP_STATUS_SELECT  0x10
#define LP_STATUS_PE      0x20

static unsigned int lp_bytes_written = 0;

static int lp_raw_status(void)
{
    return inb(LP_STATUS) & 0xff;
}

int lp_present(void)
{
    int st = lp_raw_status();

    /* A floating bus (no parallel port / -parallel none) reads back 0xff;
     * QEMU's emulated port returns a status register with the control
     * lines driven. Busy is tracked separately by the write loop. */
    return st != 0xff;
}

int lpopen(dev_t dev, int flag)
{
    (void)flag;
    if (minor(dev) != 0 || !lp_present()) {
        u.u_error = ENXIO;
        return 0;
    }
    /* Assert /INIT briefly, keep strobe high and select active low. */
    outb(LP_CONTROL, 0x08);
    outb(LP_CONTROL, 0x0c);
    return 0;
}

int lpclose(dev_t dev, int flag)
{
    (void)dev;
    (void)flag;
    outb(LP_CONTROL, 0x0c);
    return 0;
}

int lpread(dev_t dev)
{
    (void)dev;
    u.u_error = EINVAL;
    return 0;
}

static int lp_wait_ready(void)
{
    int spin;

    for (spin = 0; spin < 200000; spin++) {
        if ((lp_raw_status() & LP_STATUS_NOTBUSY) != 0)
            return 0;
    }
    return -1;
}

int lpwrite(dev_t dev)
{
    (void)dev;
    if (!lp_present()) {
        u.u_error = ENXIO;
        return 0;
    }
    while (u.u_count > 0) {
        int ch = fubyte(u.u_base);

        if (ch < 0) {
            u.u_error = EFAULT;
            return 0;
        }
        if (lp_wait_ready() < 0) {
            u.u_error = EIO;
            return 0;
        }
        outb(LP_DATA, ch & 0xff);
        outb(LP_CONTROL, 0x0d); /* data strobe low (inverted) */
        outb(LP_CONTROL, 0x0c); /* strobe high: latch */
        u.u_base++;
        u.u_count--;
        lp_bytes_written++;
    }
    return 0;
}

int lpioctl(dev_t dev, int cmd, caddr_t addr, int flag)
{
    (void)dev;
    (void)flag;
    if (cmd == LP_IOCTL_STATUS) {
        struct lp_status st;
        int raw = lp_raw_status();

        st.present = (unsigned int)lp_present();
        st.ready = (raw & LP_STATUS_NOTBUSY) ? 1U : 0U;
        st.paper_end = (raw & LP_STATUS_PE) ? 1U : 0U;
        st.selected = (raw & LP_STATUS_SELECT) ? 1U : 0U;
        st.error = (raw & LP_STATUS_ERROR) ? 0U : 1U;
        st.raw_status = (unsigned int)raw;
        st.bytes_written = lp_bytes_written;
        if (copyout((caddr_t)&st, addr, sizeof(st)) < 0)
            u.u_error = EFAULT;
        return 0;
    }
    u.u_error = EINVAL;
    return 0;
}
