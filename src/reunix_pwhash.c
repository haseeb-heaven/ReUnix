/* ReUnix project code; not part of original Research Unix V7. */
/* Host helper used by the image build to generate PBKDF2 password hashes. */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <v7_auth.h>

static int hex_value(int ch)
{
    if (ch >= '0' && ch <= '9') {
        return ch - '0';
    }
    if (ch >= 'a' && ch <= 'f') {
        return ch - 'a' + 10;
    }
    if (ch >= 'A' && ch <= 'F') {
        return ch - 'A' + 10;
    }
    return -1;
}

int main(int argc, char **argv)
{
    unsigned char salt[REUNIX_AUTH_SALT_BYTES];
    char output[160];
    size_t i;

    if (argc < 2 || argc > 3) {
        fprintf(stderr, "usage: reunix-pwhash PASSWORD [SALT_HEX]\n");
        return 2;
    }
    if (argc == 3) {
        if (strlen(argv[2]) != REUNIX_AUTH_SALT_BYTES * 2) {
            fprintf(stderr, "salt must be %d hex digits\n",
                    REUNIX_AUTH_SALT_BYTES * 2);
            return 2;
        }
        for (i = 0; i < REUNIX_AUTH_SALT_BYTES; i++) {
            int high = hex_value((unsigned char)argv[2][i * 2]);
            int low = hex_value((unsigned char)argv[2][i * 2 + 1]);
            if (high < 0 || low < 0) {
                fprintf(stderr, "salt is not hexadecimal\n");
                return 2;
            }
            salt[i] = (unsigned char)((high << 4) | low);
        }
    } else {
        uint32_t state = (uint32_t)time(NULL) ^ ((uint32_t)getpid() << 16);
        for (i = 0; i < REUNIX_AUTH_SALT_BYTES; i++) {
            state = state * 1664525U + 1013904223U;
            salt[i] = (unsigned char)(state >> 24);
        }
    }
    if (reunix_make_password_hash(argv[1], salt, output, sizeof(output)) != 0) {
        fprintf(stderr, "cannot compute password hash\n");
        return 1;
    }
    printf("%s\n", output);
    return 0;
}
