/* ReUnix project code; not part of original Research Unix V7. */
/* W3 upstream dependency check: real upstream zlib deflate/inflate/crc32 on the V7 guest. */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <zlib.h>

static const char sample[] =
    "ReUnix W3 upstream dependency chain: zlib 1.3.1 built from the upstream tarball "
    "against the AT&T Research Unix V7 userland. The quick brown fox jumps over the lazy dog. "
    "Pack my box with five dozen liquor jugs. 0123456789 0123456789 0123456789.";

int main(void)
{
    unsigned char compressed[1024];
    unsigned char restored[1024];
    uLongf compressed_length = sizeof(compressed);
    uLongf restored_length = sizeof(restored);
    unsigned long checksum = (unsigned long)crc32(0L, Z_NULL, 0);
    const char *version = zlibVersion();

    checksum = (unsigned long)crc32(checksum, (const Bytef *)sample, (uInt)(sizeof(sample) - 1));
    if (compress(compressed, &compressed_length, (const Bytef *)sample, (uLong)(sizeof(sample) - 1)) != Z_OK) {
        printf("REUNIX_W3_ZLIB_FAIL compress\n");
        return 1;
    }
    if (uncompress(restored, &restored_length, compressed, compressed_length) != Z_OK) {
        printf("REUNIX_W3_ZLIB_FAIL uncompress\n");
        return 1;
    }
    if (restored_length != sizeof(sample) - 1 || memcmp(restored, sample, restored_length) != 0) {
        printf("REUNIX_W3_ZLIB_FAIL roundtrip\n");
        return 1;
    }
    printf("REUNIX_W3_ZLIB zlib=%s raw=%lu compressed=%lu crc32=%08lx\n",
           version, (unsigned long)(sizeof(sample) - 1), (unsigned long)compressed_length, checksum);
    printf("REUNIX_W3_ZLIB_OK\n");
    return 0;
}
