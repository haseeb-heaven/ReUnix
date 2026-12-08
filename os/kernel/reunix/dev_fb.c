/* ReUnix project code; not part of original Research Unix V7.
 * Bochs/QEMU VBE linear framebuffer driver (/dev/fb0, char major 8).
 * Discovers the PCI VGA BAR0 physical address, maps it at 0x80000000 via
 * kernel page table slot 512, and programs 1280x720x32bpp mode. */

#define REUNIX_KERNEL
#include "../h/param.h"
#include "../h/systm.h"
#include "../h/dir.h"
#include "../h/user.h"
#include "../h/buf.h"
#include "../h/map.h"
#include "reunix/v7_devices.h"

extern unsigned int reunix_mem_detected_pages;
extern unsigned int reunix_mem_usable_pages;
extern unsigned int reunix_mem_reserved_pages;
extern unsigned int reunix_rtc_valid;

#define PCI_CONFIG_ADDR_PORT 0x0cf8
#define PCI_CONFIG_DATA_PORT 0x0cfc

#define BOCHS_VGA_VENDOR_ID 0x1234U
#define BOCHS_VGA_DEVICE_ID 0x1111U

#define VBE_DISPI_IOPORT_INDEX 0x01ce
#define VBE_DISPI_IOPORT_DATA 0x01cf

#define VBE_DISPI_INDEX_ID 0x0
#define VBE_DISPI_INDEX_XRES 0x1
#define VBE_DISPI_INDEX_YRES 0x2
#define VBE_DISPI_INDEX_BPP 0x3
#define VBE_DISPI_INDEX_ENABLE 0x4
#define VBE_DISPI_INDEX_VIRT_WIDTH 0x6
#define VBE_DISPI_INDEX_X_OFFSET 0x8
#define VBE_DISPI_INDEX_Y_OFFSET 0x9

#define VBE_DISPI_DISABLED 0x00U
#define VBE_DISPI_ENABLED 0x01U
#define VBE_DISPI_LFB_ENABLED 0x40U

#define REUNIX_FB_WIDTH 1280U
#define REUNIX_FB_HEIGHT 720U
#define REUNIX_FB_BPP 32U
#define REUNIX_FB_PITCH (REUNIX_FB_WIDTH * 4U)
#define REUNIX_FB_SIZE_BYTES (REUNIX_FB_PITCH * REUNIX_FB_HEIGHT)
#define REUNIX_FB_PAGE_COUNT (REUNIX_FB_SIZE_BYTES / PGSZ)

#define REUNIX_FB_VIRT_BASE 0x80000000U
#define REUNIX_FB_PT_VADDR 0x7ff99000U

static unsigned int fb_phys_addr = 0U;
static int fb_is_open = 0;
static int fb_tick_chan = 0;

static void fb_tick_wakeup(caddr_t arg)
{
    wakeup(arg);
}

static unsigned int pci_read_config32(unsigned int bus, unsigned int device, unsigned int func, unsigned int offset)
{
    unsigned int address = 0x80000000U |
                           ((bus & 0xffU) << 16) |
                           ((device & 0x1fU) << 11) |
                           ((func & 0x07U) << 8) |
                           (offset & 0xfcU);
    outl(PCI_CONFIG_ADDR_PORT, address);
    return inl(PCI_CONFIG_DATA_PORT);
}

static unsigned int discover_bochs_vga_bar0(void)
{
    for (unsigned int device = 0U; device < 32U; device++) {
        unsigned int vendor_device = pci_read_config32(0U, device, 0U, 0x00U);
        unsigned int vendor = vendor_device & 0xffffU;
        unsigned int dev_id = (vendor_device >> 16) & 0xffffU;

        if (vendor == BOCHS_VGA_VENDOR_ID && dev_id == BOCHS_VGA_DEVICE_ID) {
            unsigned int bar0 = pci_read_config32(0U, device, 0U, 0x10U);
            return bar0 & ~0x0fU;
        }
    }
    return 0U;
}

static void vbe_write_reg(unsigned int index, unsigned int value)
{
    outw(VBE_DISPI_IOPORT_INDEX, (int)index);
    outw(VBE_DISPI_IOPORT_DATA, (int)value);
}

static void map_framebuffer_pages(unsigned int phys_base)
{
    volatile unsigned int *fb_page_table = (volatile unsigned int *)REUNIX_FB_PT_VADDR;

    for (unsigned int page = 0U; page < REUNIX_FB_PAGE_COUNT; page++) {
        fb_page_table[page] = (phys_base + page * PGSZ) | 0x13U;
    }
    invd();
}

int fbopen(dev_t dev, int flag)
{
    (void)flag;

    if (minor(dev) != 0) {
        u.u_error = ENXIO;
        return 0;
    }

    if (fb_phys_addr == 0U) {
        fb_phys_addr = discover_bochs_vga_bar0();
        if (fb_phys_addr == 0U) {
            u.u_error = ENXIO;
            return 0;
        }
        map_framebuffer_pages(fb_phys_addr);
    }

    if (!fb_is_open) {
        vbe_write_reg(VBE_DISPI_INDEX_ENABLE, VBE_DISPI_DISABLED);
        vbe_write_reg(VBE_DISPI_INDEX_XRES, REUNIX_FB_WIDTH);
        vbe_write_reg(VBE_DISPI_INDEX_YRES, REUNIX_FB_HEIGHT);
        vbe_write_reg(VBE_DISPI_INDEX_BPP, REUNIX_FB_BPP);
        vbe_write_reg(VBE_DISPI_INDEX_VIRT_WIDTH, REUNIX_FB_WIDTH);
        vbe_write_reg(VBE_DISPI_INDEX_X_OFFSET, 0U);
        vbe_write_reg(VBE_DISPI_INDEX_Y_OFFSET, 0U);
        vbe_write_reg(VBE_DISPI_INDEX_ENABLE, VBE_DISPI_ENABLED | VBE_DISPI_LFB_ENABLED);
        fb_is_open = 1;
        printf("REUNIX_FB_OK %ux%ux%u phys=0x%x\n",
               REUNIX_FB_WIDTH, REUNIX_FB_HEIGHT, REUNIX_FB_BPP, fb_phys_addr);
    }
    return 0;
}

int fbclose(dev_t dev, int flag)
{
    (void)dev;
    (void)flag;

    if (fb_is_open) {
        vbe_write_reg(VBE_DISPI_INDEX_ENABLE, VBE_DISPI_DISABLED);
        fb_is_open = 0;
    }
    return 0;
}

int fbread(dev_t dev)
{
    (void)dev;
    u.u_error = EINVAL;
    return 0;
}

int fbwrite(dev_t dev)
{
    unsigned int offset;
    unsigned int count;

    (void)dev;
    if (!fb_is_open) {
        u.u_error = ENXIO;
        return 0;
    }
    if (u.u_offset < 0 || (unsigned long)u.u_offset >= REUNIX_FB_SIZE_BYTES) {
        return 0;
    }
    offset = (unsigned int)u.u_offset;
    count = (unsigned int)u.u_count;
    if (count > REUNIX_FB_SIZE_BYTES - offset) {
        count = REUNIX_FB_SIZE_BYTES - offset;
    }
    iomove((caddr_t)(REUNIX_FB_VIRT_BASE + offset), (int)count, B_WRITE);
    return 0;
}

int fbioctl(dev_t dev, int cmd, caddr_t addr, int flag)
{
    (void)dev;
    (void)flag;

    if (!fb_is_open) {
        u.u_error = ENXIO;
        return 0;
    }

    if (cmd == REUNIX_FB_IOCTL_GET_INFO) {
        struct reunix_fb_info info;
        info.width = REUNIX_FB_WIDTH;
        info.height = REUNIX_FB_HEIGHT;
        info.pitch = REUNIX_FB_PITCH;
        info.bpp = REUNIX_FB_BPP;
        info.phys_addr = fb_phys_addr;
        if (copyout((caddr_t)&info, addr, sizeof(info)) < 0) {
            u.u_error = EFAULT;
        }
        return 0;
    }

    if (cmd == REUNIX_FB_IOCTL_BLIT_RECT) {
        struct reunix_fb_blit blit;
        int start_x;
        int start_y;
        int end_x;
        int end_y;
        unsigned int copy_width;
        unsigned int row_bytes;

        if (copyin(addr, (caddr_t)&blit, sizeof(blit)) < 0) {
            u.u_error = EFAULT;
            return 0;
        }
        if (blit.pixels == NULL || blit.width == 0U || blit.height == 0U ||
            blit.src_stride_pixels < blit.width) {
            u.u_error = EINVAL;
            return 0;
        }

        start_x = blit.x;
        start_y = blit.y;
        end_x = blit.x + (int)blit.width;
        end_y = blit.y + (int)blit.height;
        if (start_x < 0) {
            start_x = 0;
        }
        if (start_y < 0) {
            start_y = 0;
        }
        if (end_x > (int)REUNIX_FB_WIDTH) {
            end_x = (int)REUNIX_FB_WIDTH;
        }
        if (end_y > (int)REUNIX_FB_HEIGHT) {
            end_y = (int)REUNIX_FB_HEIGHT;
        }
        if (start_x >= end_x || start_y >= end_y) {
            return 0;
        }

        copy_width = (unsigned int)(end_x - start_x);
        row_bytes = copy_width * 4U;

        if (start_x == 0 && copy_width == REUNIX_FB_WIDTH &&
            blit.src_stride_pixels == REUNIX_FB_WIDTH) {
            unsigned int src_y0 = (unsigned int)(start_y - blit.y);
            unsigned int copy_height = (unsigned int)(end_y - start_y);
            const reunix_u32 *src_ptr = blit.pixels + src_y0 * blit.src_stride_pixels;
            reunix_u32 *dst_ptr = (reunix_u32 *)REUNIX_FB_VIRT_BASE +
                                  (unsigned int)start_y * REUNIX_FB_WIDTH;
            if (copyin((caddr_t)src_ptr, (caddr_t)dst_ptr,
                       (int)(copy_height * row_bytes)) < 0) {
                u.u_error = EFAULT;
                return 0;
            }
            return 0;
        }

        for (int row = start_y; row < end_y; row++) {
            unsigned int src_y = (unsigned int)(row - blit.y);
            unsigned int src_x = (unsigned int)(start_x - blit.x);
            const reunix_u32 *src_ptr = blit.pixels + src_y * blit.src_stride_pixels + src_x;
            reunix_u32 *dst_ptr = (reunix_u32 *)REUNIX_FB_VIRT_BASE +
                                  (unsigned int)row * REUNIX_FB_WIDTH + (unsigned int)start_x;
            if (copyin((caddr_t)src_ptr, (caddr_t)dst_ptr, (int)row_bytes) < 0) {
                u.u_error = EFAULT;
                return 0;
            }
        }
        return 0;
    }

    if (cmd == REUNIX_FB_IOCTL_GET_MEM_INFO) {
        struct reunix_mem_info minfo;
        reunix_u32 free_pages = 0U;
        int saved_ipl = spl7();

        for (int i = 0; i < CMAPSIZ && coremap[i].m_size != 0U; i++) {
            free_pages += coremap[i].m_size;
        }
        splx(saved_ipl);

        minfo.page_size = 4096U;
        minfo.detected_pages = reunix_mem_detected_pages;
        minfo.usable_pages = reunix_mem_usable_pages;
        minfo.free_pages = free_pages;
        minfo.used_pages = reunix_mem_usable_pages > free_pages
                               ? reunix_mem_usable_pages - free_pages
                               : 0U;
        minfo.reserved_pages = reunix_mem_reserved_pages;
        if (copyout((caddr_t)&minfo, addr, sizeof(minfo)) < 0) {
            u.u_error = EFAULT;
        }
        return 0;
    }

    if (cmd == REUNIX_FB_IOCTL_GET_TIME_INFO) {
        struct reunix_time_info tinfo;
        tinfo.utc_epoch = (reunix_u32)time;
        tinfo.rtc_valid = reunix_rtc_valid;
        if (copyout((caddr_t)&tinfo, addr, sizeof(tinfo)) < 0) {
            u.u_error = EFAULT;
        }
        return 0;
    }

    if (cmd == REUNIX_FB_IOCTL_WAIT_TICK) {
        int saved_ipl = spl6();
        timeout(fb_tick_wakeup, (caddr_t)&fb_tick_chan, 1);
        sleep((caddr_t)&fb_tick_chan, PZERO + 1);
        splx(saved_ipl);
        return 0;
    }

    u.u_error = ENOTTY;
    return 0;
}
