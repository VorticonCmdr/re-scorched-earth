/* exitquote.c -- the random war quotation shown when the program exits
 * (Ghidra segment 269a).
 *
 *     BCC -c -ml -N -v exitquote.c      (-N on)
 *
 * print_exit_quote (269a:0001, len 0x191, myoff 0):   BYTE-EXACT 0/401 (-N)
 *   (the only tweak to the first draft: the tail is `return printf("    \300\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\331\n");`
 *   with printf declared int, for the single trailing eb00 -- a bare
 *   `printf(...); return;` adds a dead eb02.  See [[exit-jump-idiom]].)
 *   Picks a random quotation (random_quote fills its number and returns the
 *   text, which contains up to two embedded '\n's), splits it into up to three
 *   lines at the newlines, and draws them centred in a text box together with
 *   the author (quote_author).  A single-line quote is pushed down onto the
 *   second row.  All integer (no FP).
 *
 * Structure (byte offsets):
 *   quote = random_quote(&num);            // 0x11  ss:&num -> text in dx:ax
 *   line1 = strchr(quote,'\n');            // 0x24  split, else ds:0x114d ("")
 *     if (line1) { *line1 = 0; line1++; } else line1 = "";
 *   line2 = strchr(line1,'\n');            // 0x56  split, else ds:0x114e ("")
 *     if (line2) { *line2 = 0; line2++; } else line2 = "";
 *   if (*line1 == 0 && *line2 == 0) {      // 0x88  single-line quote
 *       line1 = quote; quote = "";      //       move text to row 2
 *   }
 *   len  = strlen(quote);  len1 = strlen(line1);  len2 = strlen(line2); // si,[bp-4],[bp-6]
 *   printf("%s", g_exit_text);                                 // 0xe0
 *   printf("    \263  %s%*s \263    ", quote, 0x43-len,  "");              // 0xf0
 *   printf("    \263  %s%*s \263    ", line1, 0x43-len1, "");              // 0x10c
 *   printf("    \263  %s%*s \263    ", line2, 0x43-len2, "");              // 0x129
 *   quote = quote_author(num);             // 0x146  (reuses the quote slot)
 *   len = strlen(quote);                   // 0x155  si
 *   printf("    \263 %*s - %s   \263    ", 0x3f-len, "", quote);               // 0x165
 *   printf("    \300\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\331\n");                                       // 0x181
 *   return;                                // 0x18d dead eb00 before epilogue
 *
 * Register/stack: only si is saved (one register var, `len`).  Stack slots in
 * declaration order: num[bp-2], len1[bp-4], len2[bp-6], quote[bp-a..7],
 * line1[bp-e..b], line2[bp-12..f].  Far pointers take two slots.
 *
 * All the data references ("".."    \300\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\331\n", g_exit_text) are DGROUP string/format
 * literals; cmpfn masks the displacement, so only the push-ds;push-imm16 shape
 * matters, not the exact offset.  The four library far calls (strchr, strlen,
 * printf) are inter-segment, so fully masked (no far-call-opt byte).
 *
 * UNCERTAINTIES for the parent:
 *  - the trailing dead `eb00` (0x18d): drafted with an explicit `return;`.  If
 *    that yields the `eb02; eb00` PAIR instead of the single `eb00`, drop the
 *    `return;` and let it fall off (see aisolve vs drawicon tail notes).
 *  - printf (0x50b2) is variadic; declared K&R with no prototype so each
 *    argument is pushed in its natural width (far ptr = push ds;push off,
 *    int = push word).  Order verified right-to-left against every call.
 *  - `*line1 == 0 && *line2 == 0` is one && block (each operand's non-zero
 *    jumps to the same skip 0xae); ==0 stays a byte compare, no (int) cast.
 *  - strchr/strlen assumed to be the large-model library funcs (far); names are
 *    masked so only the (far_ptr[,int]) arg shape matters.
 *
 * verify:
 *   python3 tools/cmpfn.py toolchain/dos/WORK/EXITQUOTE.OBJ EXITQUOTE_TEXT 269a:0001 0x191 0x0
 */

/* DGROUP string/format literals (masked offsets shown for reference) */

char g_exit_text[] = "\332\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\277\263 Thank you for playing the shareware version of Scorched Earth.  If you enjoy \263\263 this game (and don't we all?), you are encouraged to register it.            \263\263                                                                              \263\263 Basic registration costs $20, and includes a disk with the registered        \263\263 version - including 25 new mountains and enabling the triple-turreted tank.  \263\263 Deluxe registration costs $30, and includes the above, plus a printed,       \263\263 illustrated copy of the manual.                                              \263\263                                                                              \263\263 For more information, consult the files README and ORDER.FRM                 \263\306\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\315\265\263 Scorch HQ can be reached at:                                                 \263\263                                                                              \263\263      Wendell Hicken                Internet  : whicken@itis.com              \263\263      P.O. Box 1215                 Ftp Site  : tower.itis.com/pub/scorch     \263\263      Whittier, CA 90609-1215       Web Site  : http://tower.itis.com/scorch  \263\263                                                                              \263\300\304\304\304\302\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\302\304\304\304\331"; /* 0x0bac */

extern char far *random_quote();        /* 3bf3:000b : (int far *num) -> text */
extern char far *quote_author();        /* 3bf3:0044 : (int num) -> author   */
extern char far *strchr();              /* far strchr(str, ch)              */
extern int       strlen();              /* far strlen(str)                  */
extern int       printf();           /* 0x50b2 : variadic box printer    */

print_exit_quote()
{
    int num;                    /* [bp-2] */
    int len1;                   /* [bp-4] */
    int len2;                   /* [bp-6] */
    char far *quote;            /* [bp-a..7] */
    char far *line1;            /* [bp-e..b] */
    char far *line2;            /* [bp-12..f] */
    register int len;           /* si */

    quote = random_quote(&num);
    line1 = strchr(quote, '\n');
    if (line1 != 0) {
        *line1 = 0;
        line1++;
    } else {
        line1 = "";
    }
    line2 = strchr(line1, '\n');
    if (line2 != 0) {
        *line2 = 0;
        line2++;
    } else {
        line2 = "";
    }
    if (*line1 == 0 && *line2 == 0) {
        line1 = quote;
        quote = "";
    }
    len = strlen(quote);
    len1 = strlen(line1);
    len2 = strlen(line2);
    printf("%s", g_exit_text);
    printf("    \263  %s%*s \263    ", quote, 0x43 - len, "");
    printf("    \263  %s%*s \263    ", line1, 0x43 - len1, "");
    printf("    \263  %s%*s \263    ", line2, 0x43 - len2, "");
    quote = quote_author(num);
    len = strlen(quote);
    printf("    \263 %*s - %s   \263    ", 0x3f - len, "", quote);
    return printf("    \300\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\304\331\n");
}
