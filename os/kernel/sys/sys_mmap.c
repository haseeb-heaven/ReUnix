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

#define MMAP_BASE_PAGE 512U

extern int uplo;
extern int uphi;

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

	if (end < vp || vp < lo || end > hi)
		return 1;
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
	if (npages == 0 || npages > 256U) {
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

	paddr = (unsigned int)malloc(coremap, (int)npages);
	if (paddr == 0) {
		u.u_error = ENOMEM;
		return;
	}
	for (j = 0; j < npages; j++)
		clearseg((int)(paddr + j));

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
			mfree(coremap, (int)npages, (int)paddr);
			u.u_mmaps[slot].npages = 0;
			u.u_mmaps[slot].paddr = 0;
			sureg();
			return;
		}
	}

	u.u_mmaps[slot].prot = (unsigned short)req.prot;
	sureg();
	u.u_r.r_val1 = (int)(vpage * PGSZ);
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
			mfree(coremap, (int)u.u_mmaps[i].npages,
			    (int)u.u_mmaps[i].paddr);
			u.u_mmaps[i].vpage = 0;
			u.u_mmaps[i].npages = 0;
			u.u_mmaps[i].prot = 0;
			u.u_mmaps[i].flags = 0;
			u.u_mmaps[i].paddr = 0;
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
		if (u.u_mmaps[i].npages != 0) {
			mfree(coremap, (int)u.u_mmaps[i].npages,
			    (int)u.u_mmaps[i].paddr);
			u.u_mmaps[i].vpage = 0;
			u.u_mmaps[i].npages = 0;
			u.u_mmaps[i].prot = 0;
			u.u_mmaps[i].flags = 0;
			u.u_mmaps[i].paddr = 0;
		}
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
