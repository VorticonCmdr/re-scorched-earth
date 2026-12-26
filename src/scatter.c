/* scatter.c -- the scatter screen transition (Ghidra segment 2676).
 *
 *     BCC -c -ml -N -v scatter.c       (-N on)
 *
 * A stateful "scatter" iterator over a WxH grid.  scatter_begin sets up a
 * bit-interleave scheme (X bits and Y bits woven together by relative width);
 * scatter_next walks the LFSR-style index, de-interleaves it back into (x,y),
 * skips out-of-range cells, and reports each in-range cell exactly once.
 */


int g_scat_x0;                          /* 0xce1c : x origin           */
int g_scat_y0;                          /* 0xce1e : y origin           */
int g_scat_xmax;                        /* 0xce20 : x extent           */
int g_scat_ymax;                        /* 0xce22 : y extent           */
unsigned long g_scat_index;             /* 0xce24 : current index      */
unsigned long g_scat_interleave;        /* 0xce28 : X/Y bit selector   */
unsigned long g_scat_end;               /* 0xce2c : one past last index */
int g_scat_totbits;                     /* 0xce30 : xbits + ybits      */
int g_scat_xsmaller;                    /* 0xce32 : xbits < ybits      */

/* scatter_bit_width (2676:0003): number of bits needed to hold x (signed). */
scatter_bit_width(x)
int x;
{
    int n;

    n = 0;
    while (x) {
        x >>= 1;
        n++;
    }
    return n;
}

/* scatter_begin (2676:0025): set the grid, compute the X/Y bit interleave mask
 * (wider axis gets bits first, ties broken by g_scat_xsmaller), reset the index
 * to 0 and the end to 2^totbits.  Returns the end (number of index states). */
long scatter_begin(width, height, xmax, ymax)
int width, height, xmax, ymax;
{
    int xbits;            /* di */
    int ybits;            /* si */
    unsigned long bit;    /* [bp-2:-4] */

    g_scat_x0 = width;
    g_scat_y0 = height;
    g_scat_xmax = xmax;
    g_scat_ymax = ymax;
    xbits = scatter_bit_width(g_scat_xmax);
    ybits = scatter_bit_width(g_scat_ymax);
    g_scat_totbits = xbits + ybits;
    g_scat_xsmaller = (xbits < ybits);
    g_scat_index = 0;
    g_scat_end = 1L << g_scat_totbits;
    g_scat_interleave = 0;
    bit = 1;
    while (xbits != 0 || ybits != 0) {
        if (xbits > ybits || (xbits == ybits && g_scat_xsmaller != 0)) {
            xbits--;
            bit <<= 1;
        }
        if (ybits > 0) {
            if (ybits > xbits || (xbits == ybits && g_scat_xsmaller == 0)) {
                ybits--;
                g_scat_interleave |= bit;
                bit <<= 1;
            }
        }
    }
    return g_scat_end;
}

/* scatter_set_range (2676:0119): seek the iterator to [start, end). */
scatter_set_range(start, end)
unsigned long start, end;
{
    g_scat_index = start;
    g_scat_end = end;
}

/* scatter_get_position (2676:0143): the current raw index. */
long scatter_get_position()
{
    return g_scat_index;
}

/* scatter_next (2676:015c): advance to the next in-range cell.  Returns 1 when
 * the index has reached the end, else writes the cell into *px,*py (offset by
 * the origin) and returns 0.
 *
 * WIP (30/224 under -N -v, down from a stale 35): body byte-exact -- the
 * deinterleave loop, index++, the xsmaller fold, and BOTH `if (x>=max) continue;`
 * guards (jl-proceed / jmp-trampoline, non-inverted) match the shipped code.
 * SOLE residual is BLOCK ORDERING at the loop tail:
 *   ORIG:  guard2 jl 0x21c ; 0x21c jmp OUTPUT(0x221) ; 0x21e TRAMPOLINE(jmp top)
 *          ; 0x221 OUTPUT ; return 0        -- output OUT OF LINE after trampoline
 *   MINE:  guard2 jl 0x21c ; 0x21c OUTPUT inline ; return 0 ; TRAMPOLINE at END
 * i.e. the 1995 build emits the shared continue-trampoline BEFORE the output and
 * jumps the proceed-path over it to the output; BC4 4.0 lays the output inline
 * and puts the trampoline last.  Length-neutral; the 30 diffs are all the shifted
 * output-block offset.  No source lever found yet (positive `&&`/nested-if would
 * invert the guards, which is wrong; `continue`/`for(;;)` already correct) -- a
 * genuine BC4 basic-block-ordering detail.  NOT fixed by the lightning else->
 * fall-through trick (that removed a dead jump; here both blocks exist, only the
 * order differs). */
scatter_next(px, py)
int far *px;
int far *py;
{
    long interleave;      /* [bp-2:-4] */
    long index;           /* [bp-6:-8] */
    int i;                /* di */
    int accy;             /* cx */
    int accx;             /* si */

    for (;;) {
        if (g_scat_index == g_scat_end)
            return 1;
        interleave = g_scat_interleave;
        index = g_scat_index;
        i = g_scat_totbits;
        accy = accx = 0;
        while (i-- > 0) {
            if (interleave & 1) {
                accx <<= 1;
                if (index & 1)
                    accx++;
            } else {
                accy <<= 1;
                if (index & 1)
                    accy++;
            }
            interleave >>= 1;
            index >>= 1;
        }
        g_scat_index++;
        if (g_scat_xsmaller != 0)
            accx = accy ^ accx;
        else
            accy = accy ^ accx;
        if (accy >= g_scat_xmax)
            continue;
        if (accx >= g_scat_ymax)
            continue;
        break;
    }
    *px = accy + g_scat_x0;
    *py = accx + g_scat_y0;
    return 0;
}
