/* ReUnix project code; not part of original Research Unix V7. */
/*
 * PC speaker tone device (/dev/pcaudio, char major 12).
 * Programs 8253/8254 PIT channel 2 and the 8255 port B speaker gate on the
 * QEMU pc machine. This is a single square-wave channel, no PCM/DAC/mixer,
 * no capture; higher-level audio hardware (AC'97/HDA/SB16) is unsupported.
 */

#define REUNIX_KERNEL
#include "../h/param.h"
#include "../h/systm.h"
#include "../h/dir.h"
#include "../h/user.h"
#include "reunix/w5_services.h"

#define PIT_CMD   0x43
#define PIT_CH2   0x42
#define PIT_HZ    1193182U
#define SPEAKER   0x61
#define MIN_DIV   32U
#define MAX_DIV   65535U

static int audio_active = 0;
static unsigned int audio_freq = 0;
static unsigned int audio_div = 0;
static int audio_open = 0;
static int audio_start_lbolt = 0;
static int audio_accum_ticks = 0;

static void audio_program(unsigned int div)
{
    int s = spl7();

    outb(PIT_CMD, 0xb6); /* channel 2, lobyte/hibyte, mode 3 square wave */
    outb(PIT_CH2, (int)(div & 0xff));
    outb(PIT_CH2, (int)((div >> 8) & 0xff));
    outb(SPEAKER, inb(SPEAKER) | 3);
    splx(s);
}

static void audio_silence(void)
{
    int s = spl7();

    outb(SPEAKER, inb(SPEAKER) & ~3);
    splx(s);
}

static unsigned int audio_ticks_now(void)
{
    unsigned int now = (unsigned int)lbolt;

    if (audio_active) {
        unsigned int delta = now - (unsigned int)audio_start_lbolt;
        audio_accum_ticks += (int)delta;
        audio_start_lbolt = (int)now;
    }
    return (unsigned int)audio_accum_ticks;
}

int pcaudioopen(dev_t dev, int flag)
{
    (void)flag;
    if (minor(dev) != 0) {
        u.u_error = ENXIO;
        return 0;
    }
    audio_open++;
    return 0;
}

int pcaudioclose(dev_t dev, int flag)
{
    (void)dev;
    (void)flag;
    if (audio_open > 0)
        audio_open--;
    if (audio_open == 0) {
        audio_ticks_now();
        audio_active = 0;
        audio_silence();
    }
    return 0;
}

int pcaudioread(dev_t dev)
{
    (void)dev;
    u.u_error = EINVAL;
    return 0;
}

int pcaudiowrite(dev_t dev)
{
    (void)dev;
    u.u_error = EINVAL;
    return 0;
}

int pcaudioioctl(dev_t dev, int cmd, caddr_t addr, int flag)
{
    (void)dev;
    (void)flag;
    if (cmd == PCAUDIO_IOCTL_SET_FREQ) {
        unsigned int freq = (unsigned int)(unsigned long)addr;
        unsigned int div;

        if (freq < PIT_HZ / MAX_DIV || freq > PIT_HZ / MIN_DIV) {
            u.u_error = EINVAL;
            return 0;
        }
        div = PIT_HZ / freq;
        if (div < MIN_DIV)
            div = MIN_DIV;
        if (div > MAX_DIV)
            div = MAX_DIV;
        if (audio_active)
            audio_ticks_now();
        audio_freq = PIT_HZ / div;
        audio_div = div;
        audio_active = 1;
        audio_start_lbolt = (int)lbolt;
        audio_program(div);
        return 0;
    }
    if (cmd == PCAUDIO_IOCTL_STOP) {
        audio_ticks_now();
        audio_active = 0;
        audio_silence();
        return 0;
    }
    if (cmd == PCAUDIO_IOCTL_GET_STATE) {
        struct pcaudio_state st;

        st.active = (unsigned int)audio_active;
        st.freq_hz = audio_freq;
        st.divisor = audio_div;
        st.ticks_played = audio_ticks_now();
        if (copyout((caddr_t)&st, addr, sizeof(st)) < 0)
            u.u_error = EFAULT;
        return 0;
    }
    u.u_error = EINVAL;
    return 0;
}
