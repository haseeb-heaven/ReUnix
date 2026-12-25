/* ReUnix project code; not part of original Research Unix V7. */
/*
 * IA-32 page-table-backed mmap(), munmap(), and mprotect() syscalls.
 */

#include "../h/param.h"
#include "../h/systm.h"
#include "../h/dir.h"
#include "../h/user.h"
#include "../h/proc.h"
#include "../h/file.h"
#include "../h/inode.h"
#include "../h/map.h"
#include "../h/seg.h"

#define V7_PROT_NONE   0
#define V7_PROT_READ   1
#define V7_PROT_WRITE  2
#define V7_PROT_EXEC   4

#define V7_MAP_SHARED  0x01
#define V7_MAP_PRIVATE 0x02
#define V7_MAP_FIXED   0x10
#define V7_MAP_ANON    0x20
#define V7_MAP_SYSV    0x40	/* ReUnix SysV shmat mapping */

#define MMAP_BASE_PAGE 512U
#define K_MAX_SHM      16
#define K_FUTEX_WAIT   0
#define K_FUTEX_WAKE   1

extern int uplo;
extern int uphi;
extern unsigned physaddr(unsigned addr);
extern int extra_pt_ensure(unsigned int vpage, unsigned int npages);

struct k_shm_region {
	unsigned int paddr;
	unsigned short npages;
	unsigned short refcnt;
};

static struct k_shm_region shm_regions[K_MAX_SHM];

static int shm_alloc(unsigned int paddr, unsigned short npages)
{
	int i;

	for (i = 0; i < K_MAX_SHM; i++) {
		if (shm_regions[i].refcnt == 0) {
			shm_regions[i].paddr = paddr;
			shm_regions[i].npages = npages;
			shm_regions[i].refcnt = 1;
			return i;
		}
	}
	return -1;
}

static void shm_incref(unsigned int paddr)
{
	int i;

	for (i = 0; i < K_MAX_SHM; i++) {
		if (shm_regions[i].refcnt > 0 && shm_regions[i].paddr == paddr) {
			shm_regions[i].refcnt++;
			return;
		}
	}
}

static void free_mmap_slot(int slot)
{
	unsigned int paddr = u.u_mmaps[slot].paddr;
	unsigned short npages = u.u_mmaps[slot].npages;
	int do_free = 1;

	if (u.u_mmaps[slot].flags & V7_MAP_SYSV) {
		/* SysV shared memory pages belong to the segment and are
		 * freed by shmctl(IPC_RMID), not by munmap. */
		u.u_mmaps[slot].vpage = 0;
		u.u_mmaps[slot].npages = 0;
		u.u_mmaps[slot].prot = 0;
		u.u_mmaps[slot].flags = 0;
		u.u_mmaps[slot].paddr = 0;
		return;
	}
	if (u.u_mmaps[slot].flags & V7_MAP_SHARED) {
		int i;
		for (i = 0; i < K_MAX_SHM; i++) {
			if (shm_regions[i].refcnt > 0 &&
			    shm_regions[i].paddr == paddr) {
				shm_regions[i].refcnt--;
				if (shm_regions[i].refcnt > 0)
					do_free = 0;
				else
					shm_regions[i].paddr = 0;
				break;
			}
		}
	}
	if (do_free && npages > 0 && paddr > 0)
		mfree(coremap, (int)npages, (int)paddr);
	u.u_mmaps[slot].vpage = 0;
	u.u_mmaps[slot].npages = 0;
	u.u_mmaps[slot].prot = 0;
	u.u_mmaps[slot].flags = 0;
	u.u_mmaps[slot].paddr = 0;
}

struct v7_mmap_req {
	unsigned int addr;
	unsigned int len;
	int prot;
	int flags;
	int fd;
	int offset;
};

static int vpage_overlaps(unsigned int vp, unsigned int npages)
{
	unsigned int i;
	unsigned int end = vp + npages;
	unsigned int lo = (unsigned int)uplo;
	unsigned int hi = (unsigned int)uphi + 1U;

	if (end < vp)
		return 1;
	if (vp < 1024U) {
		if (vp < lo || end > hi)
			return 1;
	} else {
		if (end > 16U * 1024U)
			return 1;
	}
	for (i = 0; i < U_MAX_MMAPS; i++) {
		unsigned int mlo;
		unsigned int mhi;

		if (u.u_mmaps[i].npages == 0)
			continue;
		mlo = u.u_mmaps[i].vpage;
		mhi = mlo + u.u_mmaps[i].npages;
		if (vp < mhi && end > mlo)
			return 1;
	}
	return 0;
}

static int find_free_vrange(unsigned int npages, unsigned int *out_vp)
{
	unsigned int start = (unsigned int)uplo;
	unsigned int vp;

	if (start < MMAP_BASE_PAGE)
		start = MMAP_BASE_PAGE;
	for (vp = start; vp + npages <= (unsigned int)uphi + 1U; vp++) {
		if (!vpage_overlaps(vp, npages)) {
			*out_vp = vp;
			return 0;
		}
	}
	for (vp = 1040U; vp + npages <= 16384U; vp++) {
		if (!vpage_overlaps(vp, npages)) {
			*out_vp = vp;
			return 0;
		}
	}
	return -1;
}

void sys_mmap(void)
{
	struct a {
		struct v7_mmap_req *u_req;
	} *uap;
	struct v7_mmap_req req;
	struct file *fp = NULL;
	unsigned int npages;
	unsigned int vpage = 0;
	unsigned int paddr;
	unsigned int j;
	int slot = -1;
	int i;

	uap = (struct a *)u.u_ap;
	if (copyin((caddr_t)uap->u_req, (caddr_t)&req, sizeof(req))) {
		u.u_error = EFAULT;
		return;
	}
	if (req.len == 0 || (req.prot & ~7) != 0) {
		u.u_error = EINVAL;
		return;
	}
	npages = (req.len + PGSZ - 1U) / PGSZ;
	if (npages == 0 || npages > 4096U) {
		u.u_error = ENOMEM;
		return;
	}
	if (!(req.flags & V7_MAP_ANON)) {
		if (req.offset < 0 || (req.offset & (PGSZ - 1)) != 0) {
			u.u_error = EINVAL;
			return;
		}
		fp = getf(req.fd);
		if (fp == NULL)
			return;
		if ((fp->f_flag & FREAD) == 0) {
			u.u_error = EBADF;
			return;
		}
	}

	for (i = 0; i < U_MAX_MMAPS; i++) {
		if (u.u_mmaps[i].npages == 0) {
			slot = i;
			break;
		}
	}
	if (slot < 0) {
		u.u_error = ENOMEM;
		return;
	}

	if (req.flags & V7_MAP_FIXED) {
		if ((req.addr & (PGSZ - 1U)) != 0) {
			u.u_error = EINVAL;
			return;
		}
		vpage = req.addr / PGSZ;
		if (vpage_overlaps(vpage, npages)) {
			u.u_error = ENOMEM;
			return;
		}
	} else {
		if (find_free_vrange(npages, &vpage) < 0) {
			u.u_error = ENOMEM;
			return;
		}
	}

	if (extra_pt_ensure(vpage, npages) < 0) {
		u.u_error = ENOMEM;
		return;
	}
	paddr = (unsigned int)malloc(coremap, (int)npages);
	if (paddr == 0) {
		u.u_error = ENOMEM;
		return;
	}
	for (j = 0; j < npages; j++)
		clearseg((int)(paddr + j));

	if ((req.flags & V7_MAP_SHARED) &&
	    shm_alloc(paddr, (unsigned short)npages) < 0) {
		mfree(coremap, (int)npages, (int)paddr);
		u.u_error = ENOMEM;
		return;
	}

	u.u_mmaps[slot].vpage = (unsigned short)vpage;
	u.u_mmaps[slot].npages = (unsigned short)npages;
	u.u_mmaps[slot].prot = (unsigned short)(req.prot | V7_PROT_WRITE);
	u.u_mmaps[slot].flags = (unsigned short)req.flags;
	u.u_mmaps[slot].paddr = paddr;
	sureg();

	if (fp != NULL && fp->f_inode != NULL) {
		plock(fp->f_inode);
		u.u_base = (caddr_t)(vpage * PGSZ);
		u.u_offset = (off_t)req.offset;
		u.u_count = req.len;
		u.u_segflg = 0;
		readi(fp->f_inode);
		prele(fp->f_inode);
		if (u.u_error) {
			u.u_mmaps[slot].flags = (unsigned short)req.flags;
			free_mmap_slot(slot);
			sureg();
			return;
		}
	}

	u.u_mmaps[slot].prot = (unsigned short)req.prot;
	sureg();
	u.u_r.r_val1 = (int)(vpage * PGSZ);
}

/*
 * ReUnix POSIX/SysV extension: map an existing physical shared-memory
 * region into the current process address space (used by shmat()).
 */
int mmap_attach_phys(unsigned int paddr, unsigned int npages, int prot)
{
	unsigned int vpage = 0;
	int slot = -1;
	int i;

	for (i = 0; i < U_MAX_MMAPS; i++) {
		if (u.u_mmaps[i].npages == 0) {
			slot = i;
			break;
		}
	}
	if (slot < 0)
		return -1;
	if (find_free_vrange(npages, &vpage) < 0)
		return -1;
	if (extra_pt_ensure(vpage, npages) < 0)
		return -1;
	u.u_mmaps[slot].vpage = (unsigned short)vpage;
	u.u_mmaps[slot].npages = (unsigned short)npages;
	u.u_mmaps[slot].prot = (unsigned short)(prot | V7_PROT_WRITE);
	u.u_mmaps[slot].flags = V7_MAP_SYSV;
	u.u_mmaps[slot].paddr = paddr;
	sureg();
	u.u_mmaps[slot].prot = (unsigned short)prot;
	sureg();
	return (int)(vpage * PGSZ);
}

/*
 * ReUnix POSIX/SysV extension: detach a shmat mapping by address.
 */
int mmap_detach_phys(unsigned int addr)
{
	unsigned int vpage;
	int i;

	if ((addr & (PGSZ - 1U)) != 0)
		return -1;
	vpage = addr / PGSZ;
	for (i = 0; i < U_MAX_MMAPS; i++) {
		if (u.u_mmaps[i].npages != 0 &&
		    u.u_mmaps[i].vpage == (unsigned short)vpage &&
		    (u.u_mmaps[i].flags & V7_MAP_SYSV)) {
			free_mmap_slot(i);
			sureg();
			return 0;
		}
	}
	return -1;
}

void sys_munmap(void)
{
	struct a {
		unsigned int addr;
		unsigned int len;
	} *uap;
	unsigned int vpage;
	int i;

	uap = (struct a *)u.u_ap;
	if (uap->len == 0 || (uap->addr & (PGSZ - 1U)) != 0) {
		u.u_error = EINVAL;
		return;
	}
	vpage = uap->addr / PGSZ;
	for (i = 0; i < U_MAX_MMAPS; i++) {
		if (u.u_mmaps[i].npages != 0 && u.u_mmaps[i].vpage == vpage) {
			free_mmap_slot(i);
			sureg();
			u.u_r.r_val1 = 0;
			return;
		}
	}
	u.u_error = EINVAL;
}

void sys_mprotect(void)
{
	struct a {
		unsigned int addr;
		unsigned int len;
		int prot;
	} *uap;
	unsigned int vpage;
	int i;

	uap = (struct a *)u.u_ap;
	if (uap->len == 0 || (uap->addr & (PGSZ - 1U)) != 0 ||
	    (uap->prot & ~7) != 0) {
		u.u_error = EINVAL;
		return;
	}
	vpage = uap->addr / PGSZ;
	for (i = 0; i < U_MAX_MMAPS; i++) {
		if (u.u_mmaps[i].npages != 0 && u.u_mmaps[i].vpage == vpage) {
			u.u_mmaps[i].prot = (unsigned short)uap->prot;
			sureg();
			u.u_r.r_val1 = 0;
			return;
		}
	}
	u.u_error = EINVAL;
}

void mmap_free_all(void)
{
	int i;

	for (i = 0; i < U_MAX_MMAPS; i++) {
		if (u.u_mmaps[i].npages != 0)
			free_mmap_slot(i);
	}
}

void mmap_fork_dup(void)
{
	int i;

	for (i = 0; i < U_MAX_MMAPS; i++) {
		unsigned int npages = u.u_mmaps[i].npages;
		unsigned int old_paddr = u.u_mmaps[i].paddr;
		unsigned int new_paddr;
		unsigned int j;

		if (npages == 0)
			continue;
		if (u.u_mmaps[i].flags & V7_MAP_SHARED) {
			shm_incref(old_paddr);
			continue;
		}
		new_paddr = (unsigned int)malloc(coremap, (int)npages);
		if (new_paddr == 0) {
			u.u_mmaps[i].npages = 0;
			u.u_mmaps[i].paddr = 0;
			continue;
		}
		for (j = 0; j < npages; j++)
			copyseg((int)(old_paddr + j), (int)(new_paddr + j));
		u.u_mmaps[i].paddr = new_paddr;
	}
	sureg();
}

void sys_futex(void)
{
	struct a {
		unsigned int *uaddr;
		int op;
		unsigned int val;
	} *uap;
	unsigned int phys;

	uap = (struct a *)u.u_ap;
	if (uap->uaddr == NULL || ((unsigned int)uap->uaddr & 3U) != 0) {
		u.u_error = EINVAL;
		return;
	}
	phys = physaddr((unsigned int)uap->uaddr);
	if (phys == 0) {
		u.u_error = EFAULT;
		return;
	}
	if (uap->op == K_FUTEX_WAIT) {
		unsigned int cur;
		spl6();
		cur = (unsigned int)fuword((caddr_t)uap->uaddr);
		if (cur == uap->val)
			sleep((caddr_t)phys, PPIPE);
		spl0();
		u.u_r.r_val1 = 0;
		return;
	}
	if (uap->op == K_FUTEX_WAKE) {
		wakeup((caddr_t)phys);
		u.u_r.r_val1 = 1;
		return;
	}
	u.u_error = EINVAL;
}
