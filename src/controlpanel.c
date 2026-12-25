/* controlpanel.c -- the tank control panel (Ghidra segment 27a8).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v controlpanel.c  (this module HAS the stack check -> -N on)
 *
 * Functions reconstructed so far: panel_guidance_enabled.
 */

extern int g_panel_mode;      /* 0x5108: 1 in the Auto Defense panel       */
extern int g_guidance_base;   /* 0x1be4: first guidance item group index   */
extern int g_inventory[];     /* 0x1be6: per-item owned counts             */

/* panel_guidance_enabled (27a8:000d): widget callback -- 1 if the player owns
 * any guidance item; always 0 in the Auto Defense panel. */
int panel_guidance_enabled()
{
    int i;

    if (g_panel_mode == 1)
        return 0;
    for (i = g_guidance_base + 2; i < (g_guidance_base + 1) * 2; i++) {
        if (g_inventory[i] != 0)
            return 1;
    }
    return 0;
}
