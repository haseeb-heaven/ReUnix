#ifndef REUNIX_SHA256_H
#define REUNIX_SHA256_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct reunix_sha256_context {
    uint32_t state[8];
    uint64_t bit_count;
    uint8_t buffer[64];
    size_t buffer_length;
} reunix_sha256_context;

void reunix_sha256_init(reunix_sha256_context *context);
void reunix_sha256_update(reunix_sha256_context *context, const uint8_t *data, size_t length);
void reunix_sha256_final(reunix_sha256_context *context, uint8_t digest[32]);
bool reunix_sha256_compute(const uint8_t *data, size_t length, uint8_t digest[32]);
bool reunix_sha256_file(const char *path, uint8_t digest[32]);
void reunix_sha256_hex_encode(const uint8_t digest[32], char output[65]);
void reunix_sha256_hex_decode(const char *hex, uint8_t output[32]);

#endif
