/* ReUnix project code; not part of original Research Unix V7. */
/* Clean-room C11 implementation of od(1) with POSIX -c/-b/-o/-d/-x modes. */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    int mode = 'o';
    int i = 1;
    FILE *fp = stdin;
    unsigned char buf[16];
    unsigned long offset = 0;
    size_t n;

    while (i < argc && argv[i][0] == '-' && argv[i][1] != '\0') {
        const char *p = argv[i] + 1;
        while (*p != '\0') {
            switch (*p) {
            case 'c': mode = 'c'; break;
            case 'b': mode = 'b'; break;
            case 'o': mode = 'o'; break;
            case 'd': mode = 'd'; break;
            case 'x':
            case 'h': mode = 'x'; break;
            case 'A': /* address radix: accept and ignore argument */
                i++;
                break;
            case 'v': break;
            default:
                fprintf(stderr, "od: unsupported option -%c\n", *p);
                return 1;
            }
            p++;
        }
        i++;
    }
    if (i < argc) {
        fp = fopen(argv[i], "r");
        if (fp == NULL) {
            fprintf(stderr, "od: cannot open %s\n", argv[i]);
            return 1;
        }
    }
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
        int j;
        printf("%07lo", offset);
        for (j = 0; j < (int)n; j++) {
            switch (mode) {
            case 'c': {
                static const char *esc[32] = {
                    "\\0", "\\01", "\\02", "\\03", "\\04", "\\05",
                    "\\06", "\\07", "\\b", "\\t", "\\n", "\\v",
                    "\\f", "\\r", "\\016", "\\017", "\\020", "\\021",
                    "\\022", "\\023", "\\024", "\\025", "\\026",
                    "\\027", "\\030", "\\031", "\\032", "\\033",
                    "\\034", "\\035", "\\036", "\\037"
                };
                if (buf[j] == ' ')
                    printf("   ");
                else if (buf[j] < 32)
                    printf("%4s", esc[buf[j]]);
                else if (buf[j] < 127)
                    printf("%4c", buf[j]);
                else
                    printf("%04o", buf[j]);
                break;
            }
            case 'b': printf(" %03o", buf[j]); break;
            case 'd': printf(" %03u", buf[j]); break;
            case 'x': printf(" %02x", buf[j]); break;
            default: printf(" %03o", buf[j]); break;
            }
        }
        printf("\n");
        offset += (unsigned long)n;
    }
    printf("%07lo\n", offset);
    if (fp != stdin)
        fclose(fp);
    return 0;
}
