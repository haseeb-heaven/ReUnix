/* ReUnix project code; not part of original Research Unix V7. */

#include "v7_sys.h"

static void fail(const char *msg)
{
	int len = 0;
	while (msg[len])
		len++;
	v7_write(2, msg, len);
	v7_write(2, "\n", 1);
	v7_exit(1);
}

int main(void)
{
	struct v7_mmap_req req;
	unsigned int anon_addr;
	unsigned int file_addr;
	unsigned char *p;
	unsigned char *fp;
	char buf[64];
	int fd;
	int n;
	int i;
	int pid;
	int st = 0;

	/* 1. Anonymous 2-page mmap */
	req.addr = 0;
	req.len = 8192;
	req.prot = V7_PROT_READ | V7_PROT_WRITE;
	req.flags = V7_MAP_PRIVATE | V7_MAP_ANON;
	req.fd = -1;
	req.offset = 0;
	anon_addr = v7_mmap_raw(&req);
	if (anon_addr == (unsigned int)-1 || (anon_addr & 4095U) != 0)
		fail("FAIL anon mmap");

	p = (unsigned char *)anon_addr;
	for (i = 0; i < 8192; i++) {
		if (p[i] != 0)
			fail("FAIL anon zero");
	}
	p[0] = 0xA5;
	p[4096] = 0x5A;
	if (p[0] != 0xA5 || p[4096] != 0x5A)
		fail("FAIL anon rw");

	/* 2. File-backed mmap of /etc/motd */
	fd = v7_open("/etc/motd", 0);
	if (fd < 0)
		fail("FAIL open /etc/motd");
	n = v7_read(fd, buf, sizeof(buf));
	if (n <= 0)
		fail("FAIL read /etc/motd");

	req.addr = 0;
	req.len = (unsigned int)n;
	req.prot = V7_PROT_READ;
	req.flags = V7_MAP_PRIVATE;
	req.fd = fd;
	req.offset = 0;
	file_addr = v7_mmap_raw(&req);
	v7_close(fd);
	if (file_addr == (unsigned int)-1)
		fail("FAIL file mmap");

	fp = (unsigned char *)file_addr;
	for (i = 0; i < n; i++) {
		if ((char)fp[i] != buf[i])
			fail("FAIL file content mismatch");
	}

	/* 3. mprotect RO then RW */
	if (v7_mprotect(anon_addr, 8192, V7_PROT_READ) < 0)
		fail("FAIL mprotect RO");
	if (p[0] != 0xA5 || p[4096] != 0x5A)
		fail("FAIL mprotect RO data");
	if (v7_mprotect(anon_addr, 8192, V7_PROT_READ | V7_PROT_WRITE) < 0)
		fail("FAIL mprotect RW");
	p[100] = 0x33;

	/* 4. fork() MAP_PRIVATE isolation */
	pid = v7_fork();
	if (pid < 0)
		fail("FAIL fork");
	if (pid == 0) {
		if (p[0] != 0xA5 || p[100] != 0x33 || p[4096] != 0x5A)
			fail("FAIL child view");
		p[100] = 0x99;
		v7_exit(0);
	}
	if (v7_wait(&st) < 0 || st != 0)
		fail("FAIL wait");
	if (p[100] != 0x33)
		fail("FAIL parent corrupted by child");

	/* 5. High-VA (>4 MiB) MAP_FIXED at 16 MiB (0x01000000) */
	req.addr = 0x01000000U;
	req.len = 4096;
	req.prot = V7_PROT_READ | V7_PROT_WRITE;
	req.flags = V7_MAP_PRIVATE | V7_MAP_ANON | V7_MAP_FIXED;
	req.fd = -1;
	req.offset = 0;
	if (v7_mmap_raw(&req) != 0x01000000U)
		fail("FAIL high VA mmap 16MiB");
	((volatile unsigned int *)0x01000000U)[0] = 0xCAFEBABEU;
	if (((volatile unsigned int *)0x01000000U)[0] != 0xCAFEBABEU)
		fail("FAIL high VA rw");
	if (v7_munmap(0x01000000U, 4096) < 0)
		fail("FAIL munmap high VA");

	/* 6. munmap low mappings */
	if (v7_munmap(anon_addr, 8192) < 0)
		fail("FAIL munmap anon");
	if (v7_munmap(file_addr, (unsigned int)n) < 0)
		fail("FAIL munmap file");

	v7_write(1, "REUNIX_MMAP_TEST_OK\n", 20);
	return 0;
}
