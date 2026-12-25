/* mainmenu.c -- main menu and its option enable-tests (Ghidra segment 44ed).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v mainmenu.c      (this module HAS the stack check -> -N on)
 *
 * Functions reconstructed so far: pointer_option_enabled.
 */

extern int g_mouse_found;      /* 0x6e3e */
extern int g_joystick_found;   /* 0x6e40 */

/* pointer_option_enabled (44ed:0000): the Pointer option is selectable only
 * when a mouse or a joystick was detected. */
pointer_option_enabled()
{
    return g_mouse_found != 0 || g_joystick_found != 0;
}
