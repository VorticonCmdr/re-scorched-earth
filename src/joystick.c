/* joystick.c -- joystick input conditioning (Ghidra segment 31dd).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -v joystick.c      (no -N: no stack-check prologue)
 *
 * Functions reconstructed so far: joystick_to_step.
 */

extern int g_joystick_rest_x;   /* 0x6e56: calibrated centre, x */
extern int g_joystick_rest_y;   /* 0x6e58: calibrated centre, y */
extern int g_joy_dead_zone;   /* 0x6e44: dead-zone threshold */

/* joystick_to_step (31dd:0005): subtract the rest position from a raw joystick
 * reading and quantise each axis to a -5 / 0 / +5 step. */
void joystick_to_step(px, py)
int *px;
int *py;
{
    *px = *px - g_joystick_rest_x;
    *py = *py - g_joystick_rest_y;
    if (*px < -g_joy_dead_zone)
        *px = -5;
    else if (*px > g_joy_dead_zone)
        *px = 5;
    else
        *px = 0;
    if (*py < -g_joy_dead_zone)
        *py = -5;
    else if (*py > g_joy_dead_zone)
        *py = 5;
    else
        *py = 0;
    return;
}
