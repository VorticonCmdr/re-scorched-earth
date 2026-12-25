/* laser.c -- the Laser weapon (Ghidra segment 3319).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v laser.c         (this module HAS the stack check -> -N on)
 *
 * Functions reconstructed so far: laser_stub.
 */

/* laser_stub (3319:0004): an empty fire routine -- fire_shot recognises the
 * laser by this function's address rather than by launching a projectile. */
laser_stub()
{
    return;
}
