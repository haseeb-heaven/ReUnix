/* ReUnix project code; not part of original Research Unix V7. */
/* Host-side invariant regression test for the V7 coremap allocator
 * (os/kernel/sys/malloc.c). The kernel allocator is compiled renamed so the
 * host libc keeps its own malloc(). */

#include "../../os/kernel/h/param.h"
#include "../../os/kernel/h/systm.h"
#include "../../os/kernel/h/map.h"

extern int puts(const char *s);
extern int reunix_map_malloc(struct map *mp, int size);
extern void reunix_map_mfree(struct map *mp, int size, int a);

void wakeup(caddr_t p)
{
    (void)p;
}

static int failures;

static void check(int ok, const char *message)
{
    if (!ok) {
        puts("FAIL allocator invariant");
        puts(message);
        failures++;
    }
}

static unsigned int map_free_sum(void)
{
    unsigned int sum = 0U;
    unsigned int previous_end = 0U;
    int have_previous = 0;

    for (int i = 0; i < CMAPSIZ; i++) {
        if (coremap[i].m_size == 0U) {
            return sum;
        }
        if (have_previous) {
            check(coremap[i].m_addr >= previous_end, "map sorted and non-overlapping");
        }
        previous_end = coremap[i].m_addr + coremap[i].m_size;
        have_previous = 1;
        sum += coremap[i].m_size;
    }
    check(0, "map missing terminator entry");
    return sum;
}

static unsigned int map_region_count(void)
{
    unsigned int count = 0U;

    while (count < CMAPSIZ && coremap[count].m_size != 0U) {
        count++;
    }
    return count;
}

static void reset_map(unsigned int base, unsigned int pages)
{
    for (int i = 0; i < CMAPSIZ; i++) {
        coremap[i].m_addr = 0U;
        coremap[i].m_size = 0U;
    }
    coremap[0].m_addr = base;
    coremap[0].m_size = pages;
}

static void test_coalesce_and_conserve(void)
{
    int a, b, c;

    reset_map(10U, 1000U);
    check(map_free_sum() == 1000U, "initial free sum");

    a = reunix_map_malloc(coremap, 3);
    b = reunix_map_malloc(coremap, 5);
    c = reunix_map_malloc(coremap, 2);
    check(a == 10, "first-fit base");
    check(b == 13, "first-fit next base");
    check(c == 18, "first-fit third base");
    check(map_free_sum() == 990U, "free sum after allocations");

    reunix_map_mfree(coremap, 5, b);
    check(map_free_sum() == 995U, "free sum after middle free");
    check(map_region_count() == 2U, "fragmented map region count");

    b = reunix_map_malloc(coremap, 5);
    check(b == 13, "reuse of freed hole");
    check(map_free_sum() == 990U, "free sum after reuse");

    reunix_map_mfree(coremap, 3, a);
    reunix_map_mfree(coremap, 5, b);
    reunix_map_mfree(coremap, 2, c);
    check(map_free_sum() == 1000U, "free sum after freeing all");
    check(map_region_count() == 1U, "coalesced into one region");
    check(coremap[0].m_addr == 10U, "coalesced base preserved");
}

static void test_invalid_requests(void)
{
    reset_map(1U, 100U);

    check(reunix_map_malloc(coremap, 0) == 0, "zero-size allocation rejected");
    check(reunix_map_malloc(coremap, -4) == 0, "negative-size allocation rejected");
    check(reunix_map_malloc(coremap, 101) == 0, "oversized allocation rejected");
    check(map_free_sum() == 100U, "invalid allocations leave map intact");

    reunix_map_mfree(coremap, 0, 1);
    reunix_map_mfree(coremap, -2, 1);
    check(map_free_sum() == 100U, "invalid frees leave map intact");

    /* Overflowing free range must be rejected, not wrap the map. */
    reunix_map_mfree(coremap, 0x100, 0xfffffff0);
    check(map_free_sum() == 100U, "wrapping free rejected");
    check(map_region_count() == 1U, "wrapping free leaves single region");
}

static void test_exhaust_and_rebuild(void)
{
    int blocks[200];

    reset_map(1U, 200U);
    for (int i = 0; i < 200; i++) {
        blocks[i] = reunix_map_malloc(coremap, 1);
        check(blocks[i] == i + 1, "sequential single-page allocation");
        if (blocks[i] == 0) {
            break;
        }
    }
    check(map_free_sum() == 0U, "exhausted map has no free pages");
    check(reunix_map_malloc(coremap, 1) == 0, "allocation on exhausted map fails");

    for (int i = 199; i >= 0; i--) {
        if (blocks[i] != 0) {
            reunix_map_mfree(coremap, 1, blocks[i]);
        }
    }
    check(map_free_sum() == 200U, "free sum restored after exhaustion");
    check(map_region_count() == 1U, "all pages coalesced after exhaustion");
    check(coremap[0].m_addr == 1U, "coalesced base restored");
}

static void test_fragmentation_pattern(void)
{
    int blocks[24];
    unsigned int live = 0U;
    const unsigned int initial = 500U;

    reset_map(100U, initial);
    for (int i = 0; i < 24; i++) {
        blocks[i] = reunix_map_malloc(coremap, 2);
    }
    for (int i = 0; i < 24; i++) {
        check(blocks[i] != 0, "fragmentation allocation succeeded");
        live += 2U;
    }
    for (int i = 0; i < 24; i += 2) {
        if (blocks[i] != 0) {
            reunix_map_mfree(coremap, 2, blocks[i]);
            live -= 2U;
            blocks[i] = 0;
        }
    }
    check(map_free_sum() == initial - live, "free sum tracks live blocks");
    for (int i = 0; i < 24; i++) {
        if (blocks[i] != 0) {
            reunix_map_mfree(coremap, 2, blocks[i]);
            live -= 2U;
        }
    }
    check(live == 0U, "all live blocks released");
    check(map_free_sum() == initial, "fragmentation free sum restored");
    check(map_region_count() == 1U, "fragmentation coalesced completely");
}

int main(void)
{
    reset_map(0U, 0U);
    runin = 0;
    test_coalesce_and_conserve();
    test_invalid_requests();
    test_exhaust_and_rebuild();
    test_fragmentation_pattern();

    if (failures != 0) {
        puts("FAIL allocator invariants");
        return 1;
    }
    puts("PASS allocator invariants");
    return 0;
}
