/* ReUnix project code; not part of original Research Unix V7. */
/* Host-side invariant test for E820 discovery accounting. */

#include "reunix/mem_discovery.h"

#include <stdio.h>

static int failures;

static void check(int ok, const char *message)
{
    if (!ok) {
        fprintf(stderr, "FAIL mem discovery invariant: %s\n", message);
        failures++;
    }
}

static void check_accounting(const struct reunix_mem_discovery_result *res,
                             unsigned int direct_limit)
{
    unsigned int sum = 0U;
    unsigned int previous_end = 0U;

    for (unsigned int i = 0U; i < res->region_count; i++) {
        unsigned int start = res->regions[i].start_page;
        unsigned int end = start + res->regions[i].page_count;

        check(res->regions[i].page_count > 0U, "region non-empty");
        check(end > start, "region does not wrap");
        check(end <= direct_limit, "region within direct map");
        if (i > 0U) {
            check(start >= previous_end, "regions sorted and non-overlapping");
        }
        previous_end = end;
        sum += res->regions[i].page_count;
    }
    check(sum == res->usable_pages, "usable_pages equals sum of stored regions");
    check(res->usable_pages <= res->detected_pages, "usable <= detected");
    check(res->reserved_pages == res->detected_pages - res->usable_pages,
          "reserved = detected - usable");
}

static void test_fragmented_reserved(void)
{
    struct reunix_e820_entry e820[2];
    struct reunix_mem_region reserved[70];
    struct reunix_mem_discovery_result res;

    e820[0].base = 0ULL;
    e820[0].length = 0xa0000ULL;
    e820[0].type = REUNIX_E820_TYPE_USABLE;
    e820[0].acpi_attrs = 1U;
    e820[1].base = 0x100000ULL;
    e820[1].length = 64ULL * 1024ULL * 1024ULL;
    e820[1].type = REUNIX_E820_TYPE_USABLE;
    e820[1].acpi_attrs = 1U;

    /* Overlapping and out-of-range reserved spans must not corrupt accounting. */
    for (unsigned int i = 0U; i < 70U; i++) {
        reserved[i].start_page = 100U + i * 3U;
        reserved[i].page_count = 2U;
    }
    reserved[69].start_page = 0xfffffff0U;
    reserved[69].page_count = 0x100U;

    reunix_mem_discover(e820, 2U, 16384U, reserved, 70U, &res);
    check_accounting(&res, 16384U);
    check(res.usable_pages > 0U, "usable pages remain after heavy reservations");
}

static void test_invalid_e820(void)
{
    struct reunix_e820_entry e820[2];
    struct reunix_mem_discovery_result res;

    e820[0].base = 0xfffffffffffff000ULL;
    e820[0].length = 0x2000ULL; /* 64-bit wrap */
    e820[0].type = REUNIX_E820_TYPE_USABLE;
    e820[0].acpi_attrs = 1U;
    e820[1].base = 0x0ULL;
    e820[1].length = 0xfffULL; /* smaller than one page */
    e820[1].type = REUNIX_E820_TYPE_USABLE;
    e820[1].acpi_attrs = 1U;

    reunix_mem_discover(e820, 2U, 1024U, NULL, 0U, &res);
    check_accounting(&res, 1024U);
    check(res.detected_pages <= 1024U, "wrapped entry stays bounded");
}

int main(void)
{
    test_fragmented_reserved();
    test_invalid_e820();
    if (failures != 0) {
        fprintf(stderr, "FAIL mem discovery invariants\n");
        return 1;
    }
    printf("PASS mem discovery invariants\n");
    return 0;
}
