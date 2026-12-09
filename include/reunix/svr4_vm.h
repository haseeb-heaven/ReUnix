/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#ifndef REUNIX_SVR4_VM_H
#define REUNIX_SVR4_VM_H

#include <stdbool.h>
#include <stdint.h>

#define REUNIX_VM_PAGE_SIZE 4096U
#define REUNIX_VM_USER_MIN 0x00010000U
#define REUNIX_VM_USER_MAX 0xC0000000U
#define REUNIX_VM_MAX_AREAS 64

#define REUNIX_PROT_NONE 0x0U
#define REUNIX_PROT_READ 0x1U
#define REUNIX_PROT_WRITE 0x2U
#define REUNIX_PROT_EXEC 0x4U

#define REUNIX_MAP_SHARED 0x01U
#define REUNIX_MAP_PRIVATE 0x02U
#define REUNIX_MAP_FIXED 0x10U
#define REUNIX_MAP_ANON 0x100U

typedef struct reunix_vma {
    uint32_t start;
    uint32_t end;
    uint32_t prot;
    uint32_t flags;
    bool used;
} reunix_vma;

typedef struct reunix_vm_space {
    reunix_vma areas[REUNIX_VM_MAX_AREAS];
    uint32_t next_hint;
} reunix_vm_space;

/** Initialize an IA-32 SVR4 user virtual address space. */
void reunix_vm_init(reunix_vm_space *vm);

/**
 * Map a page-aligned virtual memory region using SVR4 mmap() semantics.
 * Returns the mapped start address, or 0 on invalid arguments/OOM.
 */
uint32_t reunix_vm_mmap(reunix_vm_space *vm, uint32_t addr, uint32_t len,
                        uint32_t prot, uint32_t flags);

/** Unmap [addr, addr + len), splitting partial overlaps when needed. */
int reunix_vm_munmap(reunix_vm_space *vm, uint32_t addr, uint32_t len);

/** Update protection flags for mapped pages intersecting [addr, addr + len). */
int reunix_vm_mprotect(reunix_vm_space *vm, uint32_t addr, uint32_t len,
                       uint32_t prot);

/** Return total mapped bytes in the virtual address space. */
uint32_t reunix_vm_mapped_bytes(const reunix_vm_space *vm);

/** Look up the active VMA covering @addr, or NULL if unmapped. */
const reunix_vma *reunix_vm_find(const reunix_vm_space *vm, uint32_t addr);

#endif
