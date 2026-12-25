/* speaker.c -- PC-speaker sound (Ghidra segment 5571).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -v speaker.c          (this module has NO stack check -> -N off)
 *
 * Functions reconstructed so far: beep.
 */

extern int  g_sound_level;             /* 0xef46: 0 = off, 1 = PC speaker */
extern void sound_tone(unsigned freq); /* 0:a281  start a speaker tone */
extern void delay_ticks(unsigned ms);  /* 0:9af6  busy-wait */
extern void speaker_off(void);         /* 5571:0168 (same module, forward) */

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
