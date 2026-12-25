/* ReUnix project code; not part of original Research Unix V7. */

#include "reunix/mem_discovery.h"
#include "test_harness.h"

static void run_e820_case(unsigned long long ram_bytes, unsigned int expected_detected_pages,
                          unsigned int expected_direct_pages)
{
    struct reunix_e820_entry e820[3];
    struct reunix_mem_region reserved[3];
    struct reunix_mem_discovery_result res;
    unsigned int limit = expected_detected_pages > REUNIX_MAX_DIRECT_MAP_PAGES
                             ? REUNIX_MAX_DIRECT_MAP_PAGES
                             : expected_detected_pages;

    /* 0..640 KiB usable */
    e820[0].base = 0ULL;
    e820[0].length = 0xa0000ULL;
    e820[0].type = 1U;
    e820[0].acpi_attrs = 1U;
    /* 640 KiB..1 MiB reserved VGA/BIOS */
    e820[1].base = 0xa0000ULL;
    e820[1].length = 0x60000ULL;
    e820[1].type = 2U;
    e820[1].acpi_attrs = 1U;
    /* 1 MiB..ram_bytes usable */
    e820[2].base = 0x100000ULL;
    e820[2].length = ram_bytes - 0x100000ULL;
    e820[2].type = 1U;
    e820[2].acpi_attrs = 1U;

    reserved[0].start_page = 16U;
    reserved[0].page_count = 30U; /* kernel + early PTs */
    reserved[1].start_page = 160U;
    reserved[1].page_count = 96U; /* BIOS/VGA */
    reserved[2].start_page = 256U;
    reserved[2].page_count = limit > 4096U ? ((limit + 1023U) >> 10) - 4U : 0U;

    reunix_mem_discover(e820, 3U, limit, reserved, 3U, &res);

    UDE_CHECK_EQUAL_INT((int)expected_direct_pages, (int)res.direct_mapped_pages);
    UDE_CHECK(res.detected_pages == expected_detected_pages - 96U);
    UDE_CHECK(res.usable_pages > 0U);
    UDE_CHECK(res.usable_pages <= res.direct_mapped_pages);
    UDE_CHECK(res.region_count >= 2U);
    /* Page 0 and kernel pages 16..45 must never appear in usable regions */
    for (unsigned int i = 0U; i < res.region_count; i++) {
        unsigned int s = res.regions[i].start_page;
        unsigned int e = s + res.regions[i].page_count;
        UDE_CHECK(s >= 1U);
        UDE_CHECK(e <= 16U || s >= 46U);
        UDE_CHECK(e <= 160U || s >= 256U + reserved[2].page_count);
    }
}

void ude_test_mem_discovery(void)
{
    /* 32 MiB, 128 MiB, 512 MiB, 1 GiB, 4 GiB */
    run_e820_case(32ULL * 1024ULL * 1024ULL, 8192U, 8192U);
    run_e820_case(128ULL * 1024ULL * 1024ULL, 32768U, 32768U);
    run_e820_case(512ULL * 1024ULL * 1024ULL, 131072U, 131072U);
    run_e820_case(1024ULL * 1024ULL * 1024ULL, 262144U, REUNIX_MAX_DIRECT_MAP_PAGES);
    run_e820_case(4096ULL * 1024ULL * 1024ULL, 1048576U, REUNIX_MAX_DIRECT_MAP_PAGES);

    /* Overflow / unaligned base guard */
    struct reunix_e820_entry edge[2];
    struct reunix_mem_discovery_result res;
    edge[0].base = 0x1001ULL; /* unaligned */
    edge[0].length = 0x2000ULL;
    edge[0].type = 1U;
    edge[0].acpi_attrs = 1U;
    edge[1].base = 0xfffffffffffff000ULL; /* overflow wrap guard */
    edge[1].length = 0x2000ULL;
    edge[1].type = 1U;
    edge[1].acpi_attrs = 1U;
    reunix_mem_discover(edge, 2U, REUNIX_MAX_DIRECT_MAP_PAGES, NULL, 0U, &res);
    UDE_CHECK(res.usable_pages == 1U);
    UDE_CHECK(res.regions[0].start_page == 2U);
}
