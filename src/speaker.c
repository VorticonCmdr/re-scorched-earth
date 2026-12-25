/* speaker.c -- PC-speaker sound (Ghidra segment 5571).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -v speaker.c          (this module has NO stack check -> -N off)
 *
 * speaker_buzz, speaker_noise and speaker_sweep are never called.
 */

#include <dos.h>

extern int  g_sound_level;             /* 0xef46: 0 = off, 1 = PC speaker */
extern void sound_tone(unsigned freq); /* 0:a281  start a speaker tone */
extern int  rand();                     /* 0:1fa5 */
extern void delay_ticks(unsigned ms);  /* 0:9af6  busy-wait */
void speaker_off(void);         /* 5571:0168 (same module, forward) */

/* beep (5571:0007): a speaker tone of the given frequency for the given time,
 * but only when SOUND is set to the PC speaker (level 1). */
beep(freq, ms)
unsigned freq;
unsigned ms;
{
    if (g_sound_level == 0)
        return;
    if (g_sound_level == 1) {
        sound_tone(freq);
        delay_ticks(ms);
        speaker_off();
    }
}

/* speaker_buzz (5571:0033) */
void speaker_buzz(period, count)
int period, count;
{
    int i, j;
    int port;

    count <<= 1;
    port = inportb(0x61);
    for (i = 0; i < count; i++) {
        port ^= 2;
        outportb(0x61, port);
        for (j = 0; j < period; j++)
            ;
    }
}

/* speaker_noise (5571:0067) */
void speaker_noise(length)
long length;
{
    long t;
    int port;
    int i, n;

    n = 1;
    port = inportb(0x61);
    t = 0;
    while (t < length) {
        n = rand() % 128 * 16;
        for (i = 0; i < n; i++)
            ;
        port ^= 2;
        outportb(0x61, port);
        t += n;
    }
}

/* speaker_sweep (5571:00c8) */
void speaker_sweep(from, to, count)
int from, to, count;
{
    int period, i, j;
    int port;

    port = inportb(0x61);
    count <<= 1;
    for (period = from; period != to; ) {
        for (i = 0; i < count; i++) {
            port ^= 2;
            outportb(0x61, port);
            for (j = 0; j < period; j++)
                ;
        }
        if (from > to)
            period--;
        else
            period++;
    }
}

/* speaker_tone_on (5571:0111): timer channel 2, at least 19 Hz */
void speaker_tone_on(freq)
unsigned freq;
{
    int n;

    if (freq < 19)
        freq = 19;
    n = 1193180L / freq;
    outportb(0x43, 0xb6);
    outportb(0x42, n % 256);
    outportb(0x42, n / 256);
    n = inportb(0x61);
    outportb(0x61, n | 3);
}

/* speaker_off (5571:0168) */
void speaker_off()
{
    int port;

    port = inportb(0x61);
    outportb(0x61, port & 0xfc);
}
