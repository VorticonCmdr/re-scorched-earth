/* laser.c -- the Laser weapon (Ghidra segment 3319).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v laser.c         (this module HAS the stack check -> -N on)
 *
 * Functions reconstructed so far: laser_stub, laser_make_side_wave.
 */

extern double sin();                /* 0:1204 */
extern double cos();                /* 0:13d1 */
extern double g_laser_wave_phase;   /* 0x50ae (qword) */
extern float g_laser_wave_amp;      /* 0x50b6 (dword) */
extern double g_laser_wave_freq;    /* 0x50ba (qword) */
extern float g_laser_wave_div;      /* 0x50c2 (dword) */
extern int g_laser_wave_a[];        /* 0xd508 */
extern int g_laser_wave_b[];        /* 0xd526 */

/* laser_stub (3319:0004): an empty fire routine -- fire_shot recognises the
 * laser by this function's address rather than by launching a projectile. */
laser_stub()
{
    return;
}

/* laser_make_side_wave (3319:0016): precompute the 15-point sideways ripple
 * offsets for the laser beam, rotated to the beam's angle. */
void laser_make_side_wave(angle)
double angle;
{
    int i;
    double cx;
    double sx;

    angle = g_laser_wave_phase + angle;
    sx = sin(angle) * g_laser_wave_amp;
    cx = cos(angle) * g_laser_wave_amp;
    for (i = 0; i < 0xf; i++) {
        double t;
        t = i * g_laser_wave_freq / g_laser_wave_div;
        t = sin(t);
        g_laser_wave_a[i] = (int)(t * cx);
        g_laser_wave_b[i] = (int)(t * sx);
    }
    return;
}
