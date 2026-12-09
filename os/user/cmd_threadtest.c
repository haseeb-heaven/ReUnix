/* ReUnix project code; not part of original Research Unix V7. */

#include "v7_pthread.h"
#include "v7_sys.h"

struct shm_state {
	v7_mutex_t mtx;
	v7_cond_t cv;
	uint32_t counter;
	uint32_t child_ready;
};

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
	uint32_t shm_addr;
	struct shm_state *shm;
	int pid;
	int st = 0;
	int i;

	req.addr = 0;
	req.len = 4096;
	req.prot = V7_PROT_READ | V7_PROT_WRITE;
	req.flags = V7_MAP_SHARED | V7_MAP_ANON;
	req.fd = -1;
	req.offset = 0;
	shm_addr = v7_mmap_raw(&req);
	if (shm_addr == 0 || shm_addr == (uint32_t)-1)
		fail("FAIL mmap MAP_SHARED");

	shm = (struct shm_state *)shm_addr;
	v7_mutex_init(&shm->mtx);
	v7_cond_init(&shm->cv);
	shm->counter = 0;
	shm->child_ready = 0;

	if (v7_tls_set(0, (void *)0x1111U) != 0)
		fail("FAIL tls set parent");

	pid = v7_fork();
	if (pid < 0)
		fail("FAIL thread fork");
	if (pid == 0) {
		if (v7_tls_set(0, (void *)0x2222U) != 0 ||
		    v7_tls_get(0) != (void *)0x2222U)
			fail("FAIL tls child");
		for (i = 0; i < 200; i++) {
			v7_mutex_lock(&shm->mtx);
			shm->counter++;
			v7_mutex_unlock(&shm->mtx);
		}
		v7_mutex_lock(&shm->mtx);
		shm->child_ready = 1;
		v7_cond_signal(&shm->cv);
		v7_mutex_unlock(&shm->mtx);
		v7_exit(0);
	}

	for (i = 0; i < 200; i++) {
		v7_mutex_lock(&shm->mtx);
		shm->counter++;
		v7_mutex_unlock(&shm->mtx);
	}

	v7_mutex_lock(&shm->mtx);
	while (!shm->child_ready)
		v7_cond_wait(&shm->cv, &shm->mtx);
	v7_mutex_unlock(&shm->mtx);

	if (v7_wait(&st) < 0 || st != 0)
		fail("FAIL thread wait");
	if (shm->counter != 400U)
		fail("FAIL shared counter != 400");
	if (v7_tls_get(0) != (void *)0x1111U)
		fail("FAIL parent tls corrupted");

	if (v7_munmap(shm_addr, 4096) < 0)
		fail("FAIL munmap MAP_SHARED");

	v7_write(1, "REUNIX_THREAD_TEST_OK\n", 22);
	return 0;
}
