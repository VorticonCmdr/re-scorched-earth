/* retreat.c -- the Retreat action and its confirmation dialog (Ghidra segment
 * 3ef5).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *
 *     BCC -c -ml -N -v retreat.c       (this module HAS the stack check -> -N on)
 *
 * Functions reconstructed so far: retreat_answer_button.
 */

extern int g_retreat_answer;   /* 0xec4a: the chosen Yes/No value */

struct ritem { char _pad[0xe]; int value; };            /* value at +0x0e   */
struct rdlg  { char _pad[0x20]; struct ritem *items[1]; }; /* items[] at +0x20 */

/* retreat_answer_button (3ef5:0006): dialog button callback -- store the
 * chosen Yes/No value and return 1 to close the dialog. */
int retreat_answer_button(dlg, which)
struct rdlg *dlg;
int which;
{
    g_retreat_answer = dlg->items[which]->value;
    return 1;
}
