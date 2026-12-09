/* ReUnix project code; not part of original AT&T / Bell Labs Unix. */

#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "reunix/svr4_elf.h"

static void put_le16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v & 0xFFU);
    p[1] = (uint8_t)((v >> 8) & 0xFFU);
}

static void put_le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v & 0xFFU);
    p[1] = (uint8_t)((v >> 8) & 0xFFU);
    p[2] = (uint8_t)((v >> 16) & 0xFFU);
    p[3] = (uint8_t)((v >> 24) & 0xFFU);
}

int main(void)
{
    uint8_t img[512];
    reunix_elf32_plan plan;
    const char *interp = "/usr/lib/ld.so.1";

    memset(img, 0, sizeof(img));
    img[0] = 0x7FU;
    img[1] = (uint8_t)'E';
    img[2] = (uint8_t)'L';
    img[3] = (uint8_t)'F';
    img[4] = 1U;
    img[5] = 1U;
    img[6] = 1U;
    put_le16(img + 16, REUNIX_ET_EXEC);
    put_le16(img + 18, REUNIX_EM_386);
    put_le32(img + 20, 1U);
    put_le32(img + 24, 0x08048080U);
    put_le32(img + 28, 52U);
    put_le16(img + 42, 32U);
    put_le16(img + 44, 3U);

    /* PHDR 0: PT_LOAD text + data */
    put_le32(img + 52 + 0, REUNIX_PT_LOAD);
    put_le32(img + 52 + 4, 256U);
    put_le32(img + 52 + 8, 0x08048100U);
    put_le32(img + 52 + 16, 128U);
    put_le32(img + 52 + 20, 256U);
    put_le32(img + 52 + 24, REUNIX_PF_R | REUNIX_PF_X);
    put_le32(img + 52 + 28, 0x1000U);

    /* PHDR 1: PT_INTERP */
    memcpy(img + 200, interp, strlen(interp) + 1U);
    put_le32(img + 52 + 32 + 0, REUNIX_PT_INTERP);
    put_le32(img + 52 + 32 + 4, 200U);
    put_le32(img + 52 + 32 + 16, (uint32_t)(strlen(interp) + 1U));

    /* PHDR 2: PT_DYNAMIC */
    put_le32(img + 52 + 64 + 0, REUNIX_PT_DYNAMIC);
    put_le32(img + 52 + 64 + 8, 0x08049000U);
    put_le32(img + 52 + 64 + 20, 64U);

    assert(reunix_elf32_parse(img, sizeof(img), &plan) == REUNIX_ELF_OK);
    assert(plan.type == REUNIX_ET_EXEC);
    assert(plan.entry == 0x08048080U);
    assert(plan.load_count == 1U);
    assert(plan.loads[0].vaddr == 0x08048100U);
    assert(plan.has_interp && strcmp(plan.interp, interp) == 0);
    assert(plan.has_dynamic && plan.dynamic_vaddr == 0x08049000U);

    img[0] = 0x00U;
    assert(reunix_elf32_parse(img, sizeof(img), &plan) == REUNIX_ELF_ERR_BAD_MAGIC);

    printf("svr4-elf tests passed\n");
    return 0;
}
