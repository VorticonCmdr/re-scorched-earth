/* timer.c -- fast PC-timer driver (Ghidra segment 4b59).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v timer.c
 *
 * Reprograms the 8253 PIT (channel 0 / IRQ0) to tick n times faster and
 * installs its own handler, which forwards to the BIOS handler at the normal
 * 18.2 Hz rate so the clock keeps time.  timer_set_rate(0 or 1) restores the
 * original rate and handler; it is also registered with atexit().
 *
 * Period K&R style: timer_restore / timer_set_rate return int (implicit int),
 * which is what gives their epilogues the exact dead-pair counts in the EXE
 * (a void equivalent would emit a different number).  timer_restore reaches
 * timer_set_rate by a forward reference, so the OBJ holds a far CALL there;
 * TLINK rewrites it to the same-segment "nop; push cs; call near" form, so in
 * the final EXE that one call differs from the OBJ by design.
 */

#include <dos.h>
#include <stdlib.h>

void interrupt (*g_old_timer_vector)();   /* ee70: saved IRQ0 vector (0 = none)     */
int g_timer_countdown;                 /* ee74: ticks left until the BIOS handler */
int g_timer_speedup;                /* ee76: reload value for g_timer_countdown    */
unsigned g_timer_ticks;            /* ee78: total fast ticks since start      */

/* timer_isr (4b59:0000): the fast IRQ0 handler.  Counts ticks and, every
 * g_timer_speedup-th tick, chains to the original BIOS handler (which issues
 * the EOI); otherwise it sends the EOI itself. */
void interrupt timer_isr(void)
{
    ++g_timer_ticks;
    if (g_timer_countdown-- != 0) {
        outportb(0x20, 0x20);
    } else {
        g_timer_countdown = g_timer_speedup;
        _chain_intr(g_old_timer_vector);
    }
    return;
}

/* timer_restore (4b59:0049): atexit handler -- put the timer back to normal. */
timer_restore()
{
    return timer_set_rate(0);
}

/* timer_set_rate (4b59:0063): run the PIT n times faster (n > 1), or restore
 * the normal rate and handler (n = 0 or 1). */
int timer_set_rate(unsigned n)
{
    unsigned divisor;

    if (n <= 1) {
        g_timer_speedup = 1;
        if (g_old_timer_vector != 0) {
            _dos_setvect(8, g_old_timer_vector);
            outportb(0x43, 0x36);
            outportb(0x40, 0);
            outportb(0x40, 0);
            g_old_timer_vector = 0;
        }
    } else {
        if (g_old_timer_vector == 0)
            g_old_timer_vector = _dos_getvect(8);
        g_timer_countdown = g_timer_speedup = n;
        divisor = (unsigned)(0x10000L / n);
        disable();
        outportb(0x43, 0x36);
        outportb(0x40, divisor);
        outportb(0x40, divisor >> 8);
        enable();
        _dos_setvect(8, timer_isr);
        atexit((void (*)(void))timer_restore);
    }
    return;
}
