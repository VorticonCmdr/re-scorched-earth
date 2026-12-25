/* game.c -- main game module (Ghidra segment 33a1).
 *
 *     BCC -c -ml -N -v game.c          (-N on)
 *
 * The large central module; reconstructed so far: ctrl_break_handler.
 */

extern void quit_program();     /* 33a1:054a (intra-module) */

/* ctrl_break_handler (33a1:0004): Ctrl-Break handler installed with ctrlbrk;
 * quits the program. */
ctrl_break_handler()
{
    quit_program();
    return 0;
}
