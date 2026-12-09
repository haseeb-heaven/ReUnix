/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include "reunix/svr4_vm.h"

#include <stddef.h>
#include <string.h>

static uint32_t page_align_up(uint32_t val)
{
    uint32_t mask = REUNIX_VM_PAGE_SIZE - 1U;
    if (val > UINT32_MAX - mask)
        return 0U;
    return (val + mask) & ~mask;
}

static bool overlaps_any(const reunix_vm_space *vm, uint32_t start, uint32_t end)
{
    int i;

    for (i = 0; i < REUNIX_VM_MAX_AREAS; i++) {
        if (!vm->areas[i].used)
            continue;
        if (start < vm->areas[i].end && end > vm->areas[i].start)
            return true;
    }
    return false;
}

static int alloc_slot(reunix_vm_space *vm)
{
    int i;

    for (i = 0; i < REUNIX_VM_MAX_AREAS; i++) {
        if (!vm->areas[i].used)
            return i;
    }
    return -1;
}

void reunix_vm_init(reunix_vm_space *vm)
{
    if (vm == NULL)
        return;
    memset(vm, 0, sizeof(*vm));
    vm->next_hint = 0x40000000U;
}

uint32_t reunix_vm_mmap(reunix_vm_space *vm, uint32_t addr, uint32_t len,
                        uint32_t prot, uint32_t flags)
{
    uint32_t aligned_len;
    uint32_t start;
    uint32_t end;
    int slot;

    if (vm == NULL || len == 0U)
        return 0U;
    if ((flags & (REUNIX_MAP_SHARED | REUNIX_MAP_PRIVATE)) == 0U)
        return 0U;

    aligned_len = page_align_up(len);
    if (aligned_len == 0U)
        return 0U;

    if ((flags & REUNIX_MAP_FIXED) != 0U) {
        if ((addr & (REUNIX_VM_PAGE_SIZE - 1U)) != 0U ||
            addr < REUNIX_VM_USER_MIN || aligned_len > REUNIX_VM_USER_MAX - addr) {
            return 0U;
        }
        start = addr;
        end = start + aligned_len;
        if (reunix_vm_munmap(vm, start, aligned_len) < 0)
            return 0U;
    } else {
        start = (addr >= REUNIX_VM_USER_MIN && (addr & (REUNIX_VM_PAGE_SIZE - 1U)) == 0U)
                    ? addr
                    : vm->next_hint;
        while (start <= REUNIX_VM_USER_MAX - aligned_len) {
            if (!overlaps_any(vm, start, start + aligned_len))
                break;
            start += REUNIX_VM_PAGE_SIZE;
        }
        if (start > REUNIX_VM_USER_MAX - aligned_len ||
            overlaps_any(vm, start, start + aligned_len)) {
            start = REUNIX_VM_USER_MIN;
            while (start <= REUNIX_VM_USER_MAX - aligned_len) {
                if (!overlaps_any(vm, start, start + aligned_len))
                    break;
                start += REUNIX_VM_PAGE_SIZE;
            }
            if (start > REUNIX_VM_USER_MAX - aligned_len ||
                overlaps_any(vm, start, start + aligned_len)) {
                return 0U;
            }
        }
        end = start + aligned_len;
        if (end < REUNIX_VM_USER_MAX)
            vm->next_hint = end;
    }

    slot = alloc_slot(vm);
    if (slot < 0)
        return 0U;

    vm->areas[slot].start = start;
    vm->areas[slot].end = end;
    vm->areas[slot].prot = prot;
    vm->areas[slot].flags = flags;
    vm->areas[slot].used = true;
    return start;
}

int reunix_vm_munmap(reunix_vm_space *vm, uint32_t addr, uint32_t len)
{
    uint32_t aligned_len;
    uint32_t un_start;
    uint32_t un_end;
    int i;

    if (vm == NULL || len == 0U || (addr & (REUNIX_VM_PAGE_SIZE - 1U)) != 0U)
        return -1;
    aligned_len = page_align_up(len);
    if (aligned_len == 0U || aligned_len > UINT32_MAX - addr)
        return -1;

    un_start = addr;
    un_end = addr + aligned_len;

    for (i = 0; i < REUNIX_VM_MAX_AREAS; i++) {
        reunix_vma *v = &vm->areas[i];

        if (!v->used || un_end <= v->start || un_start >= v->end)
            continue;

        if (un_start <= v->start && un_end >= v->end) {
            v->used = false;
        } else if (un_start <= v->start && un_end < v->end) {
            v->start = un_end;
        } else if (un_start > v->start && un_end >= v->end) {
            v->end = un_start;
        } else {
            int split = alloc_slot(vm);
            if (split < 0)
                return -1;
            vm->areas[split].start = un_end;
            vm->areas[split].end = v->end;
            vm->areas[split].prot = v->prot;
            vm->areas[split].flags = v->flags;
            vm->areas[split].used = true;
            v->end = un_start;
        }
    }
    return 0;
}

int reunix_vm_mprotect(reunix_vm_space *vm, uint32_t addr, uint32_t len,
                       uint32_t prot)
{
    uint32_t aligned_len;
    uint32_t end;
    bool hit = false;
    int i;

    if (vm == NULL || len == 0U || (addr & (REUNIX_VM_PAGE_SIZE - 1U)) != 0U)
        return -1;
    aligned_len = page_align_up(len);
    if (aligned_len == 0U || aligned_len > UINT32_MAX - addr)
        return -1;

    end = addr + aligned_len;
    for (i = 0; i < REUNIX_VM_MAX_AREAS; i++) {
        if (!vm->areas[i].used)
            continue;
        if (addr < vm->areas[i].end && end > vm->areas[i].start) {
            vm->areas[i].prot = prot;
            hit = true;
        }
    }
    return hit ? 0 : -1;
}

uint32_t reunix_vm_mapped_bytes(const reunix_vm_space *vm)
{
    uint32_t sum = 0U;
    int i;

    if (vm == NULL)
        return 0U;
    for (i = 0; i < REUNIX_VM_MAX_AREAS; i++) {
        if (vm->areas[i].used)
            sum += vm->areas[i].end - vm->areas[i].start;
    }
    return sum;
}

const reunix_vma *reunix_vm_find(const reunix_vm_space *vm, uint32_t addr)
{
    int i;

    if (vm == NULL)
        return NULL;
    for (i = 0; i < REUNIX_VM_MAX_AREAS; i++) {
        if (vm->areas[i].used && addr >= vm->areas[i].start && addr < vm->areas[i].end)
            return &vm->areas[i];
    }
    return NULL;
}
