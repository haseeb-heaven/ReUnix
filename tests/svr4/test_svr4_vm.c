/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include <assert.h>
#include <stdio.h>

#include "reunix/svr4_vm.h"

int main(void)
{
    reunix_vm_space vm;
    uint32_t a1;
    uint32_t a2;
    const reunix_vma *vma;

    reunix_vm_init(&vm);

    /* Multi-page dynamic anonymous mapping (>4 MiB) succeeds cleanly. */
    a1 = reunix_vm_mmap(&vm, 0U, 8U * 1024U * 1024U,
                        REUNIX_PROT_READ | REUNIX_PROT_WRITE,
                        REUNIX_MAP_PRIVATE | REUNIX_MAP_ANON);
    assert(a1 != 0U);
    assert(reunix_vm_mapped_bytes(&vm) == 8U * 1024U * 1024U);

    /* Fixed mapping splits/replaces properly and mprotect updates flags. */
    a2 = reunix_vm_mmap(&vm, 0x08048000U, 16384U,
                        REUNIX_PROT_READ | REUNIX_PROT_EXEC,
                        REUNIX_MAP_PRIVATE | REUNIX_MAP_FIXED);
    assert(a2 == 0x08048000U);
    assert(reunix_vm_mprotect(&vm, a2, 4096U, REUNIX_PROT_READ) == 0);
    vma = reunix_vm_find(&vm, a2);
    assert(vma != NULL && vma->prot == REUNIX_PROT_READ);

    /* Unmapping the middle hole splits a single VMA into two. */
    assert(reunix_vm_munmap(&vm, a2 + 4096U, 4096U) == 0);
    assert(reunix_vm_find(&vm, a2) != NULL);
    assert(reunix_vm_find(&vm, a2 + 4096U) == NULL);
    assert(reunix_vm_find(&vm, a2 + 8192U) != NULL);

    printf("svr4-vm tests passed\n");
    return 0;
}
