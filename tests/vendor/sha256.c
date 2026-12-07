/* ReUnix project code; not part of original Research Unix V7. */

#include "sha256.h"

#include <stdio.h>
#include <string.h>

static uint32_t reunix_sha256_rotr(uint32_t value, int amount)
{
    return (value >> amount) | (value << (32 - amount));
}

static void reunix_sha256_transform(reunix_sha256_context *context, const uint8_t block[64])
{
    static const uint32_t round_constants[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
    };

    uint32_t w[64];
    uint32_t a;
    uint32_t b;
    uint32_t c;
    uint32_t d;
    uint32_t e;
    uint32_t f;
    uint32_t g;
    uint32_t h;
    int index;

    for (index = 0; index < 16; index++) {
        int offset = index * 4;
        w[index] = ((uint32_t)block[offset] << 24) | ((uint32_t)block[offset + 1] << 16) |
                   ((uint32_t)block[offset + 2] << 8) | (uint32_t)block[offset + 3];
    }
    for (index = 16; index < 64; index++) {
        uint32_t s0 = reunix_sha256_rotr(w[index - 15], 7) ^ reunix_sha256_rotr(w[index - 15], 18) ^
                      (w[index - 15] >> 3);
        uint32_t s1 = reunix_sha256_rotr(w[index - 2], 17) ^ reunix_sha256_rotr(w[index - 2], 19) ^
                      (w[index - 2] >> 10);
        w[index] = w[index - 16] + s0 + w[index - 7] + s1;
    }

    a = context->state[0];
    b = context->state[1];
    c = context->state[2];
    d = context->state[3];
    e = context->state[4];
    f = context->state[5];
    g = context->state[6];
    h = context->state[7];

    for (index = 0; index < 64; index++) {
        uint32_t s1 = reunix_sha256_rotr(e, 6) ^ reunix_sha256_rotr(e, 11) ^ reunix_sha256_rotr(e, 25);
        uint32_t choice = (e & f) ^ ((~e) & g);
        uint32_t t1 = h + s1 + choice + round_constants[index] + w[index];
        uint32_t s0 = reunix_sha256_rotr(a, 2) ^ reunix_sha256_rotr(a, 13) ^ reunix_sha256_rotr(a, 22);
        uint32_t majority = (a & b) ^ (a & c) ^ (b & c);
        uint32_t t2 = s0 + majority;
        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }

    context->state[0] += a;
    context->state[1] += b;
    context->state[2] += c;
    context->state[3] += d;
    context->state[4] += e;
    context->state[5] += f;
    context->state[6] += g;
    context->state[7] += h;
}

void reunix_sha256_init(reunix_sha256_context *context)
{
    context->state[0] = 0x6a09e667;
    context->state[1] = 0xbb67ae85;
    context->state[2] = 0x3c6ef372;
    context->state[3] = 0xa54ff53a;
    context->state[4] = 0x510e527f;
    context->state[5] = 0x9b05688c;
    context->state[6] = 0x1f83d9ab;
    context->state[7] = 0x5be0cd19;
    context->bit_count = 0;
    context->buffer_length = 0;
}

void reunix_sha256_update(reunix_sha256_context *context, const uint8_t *data, size_t length)
{
    context->bit_count += (uint64_t)length * 8;

    while (length > 0) {
        size_t space = 64 - context->buffer_length;
        size_t take = length < space ? length : space;
        memcpy(context->buffer + context->buffer_length, data, take);
        context->buffer_length += take;
        data += take;
        length -= take;
        if (context->buffer_length == 64) {
            reunix_sha256_transform(context, context->buffer);
            context->buffer_length = 0;
        }
    }
}

void reunix_sha256_final(reunix_sha256_context *context, uint8_t digest[32])
{
    uint64_t bit_count = context->bit_count;
    uint8_t block[64];
    size_t index;

    memset(block, 0, sizeof(block));
    memcpy(block, context->buffer, context->buffer_length);
    block[context->buffer_length] = 0x80;

    if (context->buffer_length < 56) {
        for (index = 0; index < 8; index++) {
            block[56 + index] = (uint8_t)((bit_count >> (56 - 8 * index)) & 0xff);
        }
    } else {
        reunix_sha256_transform(context, block);
        memset(block, 0, sizeof(block));
        block[0] = 0x80;
        for (index = 0; index < 8; index++) {
            block[56 + index] = (uint8_t)((bit_count >> (56 - 8 * index)) & 0xff);
        }
    }

    reunix_sha256_transform(context, block);

    for (index = 0; index < 8; index++) {
        digest[index * 4] = (uint8_t)(context->state[index] >> 24);
        digest[index * 4 + 1] = (uint8_t)(context->state[index] >> 16);
        digest[index * 4 + 2] = (uint8_t)(context->state[index] >> 8);
        digest[index * 4 + 3] = (uint8_t)(context->state[index]);
    }
}

bool reunix_sha256_compute(const uint8_t *data, size_t length, uint8_t digest[32])
{
    reunix_sha256_context context;

    reunix_sha256_init(&context);
    reunix_sha256_update(&context, data, length);
    reunix_sha256_final(&context, digest);
    return true;
}

bool reunix_sha256_file(const char *path, uint8_t digest[32])
{
    FILE *file;
    reunix_sha256_context context;

    file = fopen(path, "rb");
    if (file == NULL)
        return false;

    reunix_sha256_init(&context);
    uint8_t buffer[4096];
    size_t read_length;
    while ((read_length = fread(buffer, 1, sizeof(buffer), file)) > 0) {
        reunix_sha256_update(&context, buffer, read_length);
    }

    bool read_ok = !ferror(file);
    fclose(file);

    if (!read_ok)
        return false;

    reunix_sha256_final(&context, digest);
    return true;
}

void reunix_sha256_hex_encode(const uint8_t digest[32], char output[65])
{
    static const char digits[] = "0123456789abcdef";

    for (size_t index = 0; index < 32; index++) {
        output[index * 2] = digits[digest[index] >> 4];
        output[index * 2 + 1] = digits[digest[index] & 0x0f];
    }
    output[64] = '\0';
}

void reunix_sha256_hex_decode(const char *hex, uint8_t output[32])
{
    static const char digits[] = "0123456789abcdef";

    for (size_t index = 0; index < 32; index++) {
        unsigned value = 0;
        for (int digit_index = 0; digit_index < 2; digit_index++) {
            char character = hex[index * 2 + (size_t)digit_index];
            unsigned nibble = (unsigned)(strchr(digits, character) - digits);
            if (nibble > 15)
                nibble = 0;
            value = (value << 4) | nibble;
        }
        output[index] = (uint8_t)value;
    }
}
