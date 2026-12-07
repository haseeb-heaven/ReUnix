/* ReUnix project code; not part of original Research Unix V7. */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "sha256.h"

#include "test_harness.h"

void reunix_test_sha256(void)
{
    uint8_t digest[32];
    char hex[65];

    reunix_sha256_compute((const uint8_t *)"", 0, digest);
    reunix_sha256_hex_encode(digest, hex);
    UDE_CHECK(strcmp(hex, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855") == 0);

    reunix_sha256_compute((const uint8_t *)"abc", 3, digest);
    reunix_sha256_hex_encode(digest, hex);
    UDE_CHECK(strcmp(hex, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad") == 0);

    uint8_t million_a[1000000];
    memset(million_a, 'a', sizeof(million_a));
    reunix_sha256_compute(million_a, sizeof(million_a), digest);
    reunix_sha256_hex_encode(digest, hex);
    UDE_CHECK(strcmp(hex, "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0") == 0);
}
