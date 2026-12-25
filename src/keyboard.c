/* keyboard.c -- keyboard hook / queue / polling (Ghidra segment 31e6).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v keyboard.c      (this module HAS the stack check -> -N on)
 *
 * Functions reconstructed so far: kb_set_hook.
 */

typedef int (*kb_hook_fn)();

extern kb_hook_fn g_kb_hook;   /* 0xd0b4: far fn every key passes through */

/* kb_set_hook (31e6:0006): install a new key-filter hook and return the
 * previous one. */
kb_hook_fn kb_set_hook(newfn)
kb_hook_fn newfn;
{
    kb_hook_fn old;

    old = g_kb_hook;
    g_kb_hook = newfn;
    return old;
}
