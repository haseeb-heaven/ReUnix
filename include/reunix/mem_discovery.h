/* ReUnix project code; not part of original Research Unix V7.
 * Shared E820 physical memory discovery and reserved-range exclusion logic. */

#ifndef REUNIX_MEM_DISCOVERY_H
#define REUNIX_MEM_DISCOVERY_H

#define REUNIX_E820_MAX_ENTRIES 32U
#define REUNIX_E820_TYPE_USABLE 1U
#define REUNIX_PAGE_SIZE 4096U
#define REUNIX_MAX_DIRECT_MAP_PAGES 261120U /* 1020 MiB: PDEs 256..510 */

struct reunix_e820_entry {
    unsigned long long base;
    unsigned long long length;
    unsigned int type;
    unsigned int acpi_attrs;
};

struct reunix_mem_region {
    unsigned int start_page;
    unsigned int page_count;
};

struct reunix_mem_discovery_result {
    unsigned int detected_pages;
    unsigned int direct_mapped_pages;
    unsigned int usable_pages;
    unsigned int reserved_pages;
    unsigned int region_count;
    struct reunix_mem_region regions[64];
};

static inline void
reunix_mem_record_region(struct reunix_mem_discovery_result *out, unsigned int start,
                         unsigned int count)
{
    if (count == 0U) {
        return;
    }
    if (out->region_count > 0U) {
        struct reunix_mem_region *last = &out->regions[out->region_count - 1U];
        if (last->start_page + last->page_count == start) {
            last->page_count += count;
            out->usable_pages += count;
            return;
        }
    }
    if (out->region_count < 64U) {
        out->regions[out->region_count].start_page = start;
        out->regions[out->region_count].page_count = count;
        out->region_count++;
        out->usable_pages += count;
    }
}

static inline void
reunix_mem_add_usable_span(struct reunix_mem_discovery_result *out, unsigned int span_start,
                           unsigned int span_end, const struct reunix_mem_region *reserved,
                           unsigned int reserved_count)
{
    unsigned int cur = span_start;

    while (cur < span_end) {
        unsigned int next_cut = span_end;
        int inside_reserved = 0;

        for (unsigned int r = 0U; r < reserved_count && reserved != 0; r++) {
            unsigned long long r_start = reserved[r].start_page;
            unsigned long long r_end = r_start + reserved[r].page_count;

            if (reserved[r].page_count == 0U || r_end <= cur || r_start >= span_end) {
                continue;
            }
            if (r_start <= cur && cur < r_end) {
                if (r_end >= span_end) {
                    return;
                }
                cur = (unsigned int)r_end;
                inside_reserved = 1;
                break;
            }
            if (r_start > cur && r_start < next_cut) {
                next_cut = (unsigned int)r_start;
            }
        }
        if (inside_reserved) {
            continue;
        }
        if (next_cut > cur) {
            reunix_mem_record_region(out, cur, next_cut - cur);
            cur = next_cut;
        }
    }
}

static inline void
reunix_mem_discover(const struct reunix_e820_entry *entries, unsigned int entry_count,
                    unsigned int direct_limit_pages, const struct reunix_mem_region *reserved,
                    unsigned int reserved_count, struct reunix_mem_discovery_result *out)
{
    unsigned long long detected_64 = 0ULL;

    out->detected_pages = 0U;
    out->direct_mapped_pages = direct_limit_pages;
    out->usable_pages = 0U;
    out->reserved_pages = 0U;
    out->region_count = 0U;

    if (entries == 0 || entry_count == 0U) {
        if (direct_limit_pages > 1U) {
            reunix_mem_add_usable_span(out, 1U, direct_limit_pages, reserved, reserved_count);
            out->detected_pages = direct_limit_pages;
            if (out->detected_pages > out->usable_pages) {
                out->reserved_pages = out->detected_pages - out->usable_pages;
            }
        }
        return;
    }

    if (entry_count > REUNIX_E820_MAX_ENTRIES) {
        entry_count = REUNIX_E820_MAX_ENTRIES;
    }

    for (unsigned int i = 0U; i < entry_count; i++) {
        unsigned long long base = entries[i].base;
        unsigned long long len = entries[i].length;
        unsigned long long end;
        unsigned long long first_page;
        unsigned long long last_page;
        unsigned int span_start;
        unsigned int span_end;

        if (entries[i].type != REUNIX_E820_TYPE_USABLE || len < (unsigned long long)REUNIX_PAGE_SIZE) {
            continue;
        }
        end = base + len;
        if (end < base) {
            end = 0xffffffffffffffffULL;
        }
        first_page = (base + (unsigned long long)(REUNIX_PAGE_SIZE - 1U)) >> 12;
        last_page = end >> 12;
        if (last_page <= first_page) {
            continue;
        }

        detected_64 += (last_page - first_page);

        if (first_page >= (unsigned long long)direct_limit_pages) {
            continue;
        }
        span_start = first_page < 1ULL ? 1U : (unsigned int)first_page;
        span_end = last_page > (unsigned long long)direct_limit_pages
                       ? direct_limit_pages
                       : (unsigned int)last_page;
        if (span_end > span_start) {
            reunix_mem_add_usable_span(out, span_start, span_end, reserved, reserved_count);
        }
    }

    out->detected_pages = detected_64 > 0xffffffffULL ? 0xffffffffU : (unsigned int)detected_64;
    if (out->detected_pages > out->usable_pages) {
        out->reserved_pages = out->detected_pages - out->usable_pages;
    }
}

#endif
