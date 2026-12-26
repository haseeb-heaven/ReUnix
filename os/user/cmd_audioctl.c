/* ReUnix project code; not part of original Research Unix V7. */
/*
 * /usr/bin/audioctl - control the PC speaker tone device (/dev/pcaudio).
 *   audioctl info                  show driver state
 *   audioctl tone <hz> <ms>        play a tone for <ms> milliseconds
 *   audioctl off                   silence the speaker
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "v7_sys.h"
#include "reunix/w5_services.h"

static int open_audio(void)
{
    int fd = v7_open("/dev/pcaudio", V7_O_RDWR);
    if (fd < 0)
        printf("audioctl: cannot open /dev/pcaudio (errno %d)\n", v7_errno);
    return fd;
}

static int show_state(int fd)
{
    struct pcaudio_state st;

    memset(&st, 0, sizeof(st));
    if (v7_ioctl(fd, PCAUDIO_IOCTL_GET_STATE, &st) < 0) {
        printf("audioctl: GET_STATE failed (errno %d)\n", v7_errno);
        return 1;
    }
    printf("PCAUDIO_STATE active=%u freq=%u divisor=%u ticks=%u\n",
           st.active, st.freq_hz, st.divisor, st.ticks_played);
    return 0;
}

int main(int argc, char **argv)
{
    int fd;
    int rc = 0;

    if (argc < 2) {
        printf("usage: audioctl <info|tone <hz> <ms>|off>\n");
        return 1;
    }
    fd = open_audio();
    if (fd < 0)
        return 1;
    if (strcmp(argv[1], "info") == 0) {
        rc = show_state(fd);
    } else if (strcmp(argv[1], "off") == 0) {
        if (v7_ioctl(fd, PCAUDIO_IOCTL_STOP, 0) < 0)
            rc = 1;
        show_state(fd);
    } else if (strcmp(argv[1], "tone") == 0 && argc >= 4) {
        int freq = atoi(argv[2]);
        int ms = atoi(argv[3]);
        struct pcaudio_state st;

        if (freq < 20 || freq > 30000 || ms < 1 || ms > 60000) {
            printf("audioctl: frequency 20..30000 Hz, duration 1..60000 ms\n");
            v7_close(fd);
            return 1;
        }
        if (v7_ioctl(fd, PCAUDIO_IOCTL_SET_FREQ, (void *)(long)freq) < 0) {
            printf("audioctl: SET_FREQ failed (errno %d)\n", v7_errno);
            rc = 1;
        } else {
            v7_poll(0, 0, ms);
            memset(&st, 0, sizeof(st));
            v7_ioctl(fd, PCAUDIO_IOCTL_GET_STATE, &st);
            if (!st.active || st.freq_hz < (unsigned)freq - 2 ||
                st.freq_hz > (unsigned)freq + 2) {
                printf("PCAUDIO_TONE_FAIL active=%u freq=%u\n", st.active, st.freq_hz);
                rc = 1;
            } else {
                printf("PCAUDIO_TONE_OK freq=%u ticks=%u\n", st.freq_hz, st.ticks_played);
            }
        }
        v7_ioctl(fd, PCAUDIO_IOCTL_STOP, 0);
    } else {
        printf("usage: audioctl <info|tone <hz> <ms>|off>\n");
        rc = 1;
    }
    v7_close(fd);
    return rc;
}
