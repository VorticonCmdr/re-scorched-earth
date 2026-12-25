/* tracer.c -- the Tracer weapon (Ghidra segment 4d1e).
 *
 *     BCC -c -ml -N -v tracer.c        (-N on)
 */

extern int play_tone(int freq, int ms);   /* 0x4571:0007 */

/* tracer_hit (4d1e:0002): the Tracer's hit effect is only a sound. */
tracer_hit(x, y)
int x, y;
{
    return play_tone(0xc8, 0x1e);
}
