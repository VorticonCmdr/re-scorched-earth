/* random.c -- the R250 random-number module (Ghidra segment 3bf9).
 *
 * Reconstruction of Scorched Earth 1.5.  Compiled with Borland C++ 4.0:
 *     BCC -c -ml -N random.c
 * (large model, stack-overflow checking on; see docs/ and RECONSTRUCTION.md).
 * Verify as a whole translation unit: register allocation depends on TU
 * context, so an isolated function can differ from the in-module result.
 *
 * Functions appear in the original segment order so offsets line up:
 *   3bf9:0004 random_init        [BYTE-EXACT]
 *   3bf9:0099 random_raw         [BYTE-EXACT]
 *   3bf9:00f7 random_unit        [TODO: FP]
 *   3bf9:0165 pick_weighted      [TODO: FP]
 *   3bf9:01d5 normalize_weights  [TODO: FP]
 *   3bf9:0275 random_gauss       [TODO: FP]
 *   3bf9:03f4 random_direction   [TODO: FP]
 *   3bf9:048b random_below       [TODO]
 *
 * The R250 lagged-shift-register generator: a 250-word table seeded from the
 * C library rand(), advanced by XORing element j with element (j+103) mod 250.
 */
#include <stdlib.h>

int g_random_index;              /* DS:ec06 -- position in the R250 table   */
unsigned int g_rand_table[250];  /* DS:ea12 -- the 250-word state table      */

/* random_init (3bf9:0004): seed the table from rand() and make 16 rows of
 * the table linearly independent in their high bits (classic R250 setup).
 * BYTE-EXACT (149 bytes) when compiled as part of this module. */
void random_init(int seed)
{
    register int i, k;
    unsigned int andmask, ormask;

    srand(seed);
    g_random_index = 0;
    for (i = 0; i < 250; i++)
        g_rand_table[i] = rand();
    for (i = 0; i < 250; i++)
        if (rand() > 0x4000)
            g_rand_table[i] |= 0x8000;
    ormask = 0x8000;
    andmask = 0xffff;
    for (i = 0; i < 16; i++) {
        k = i * 11 + 3;
        g_rand_table[k] &= andmask;
        g_rand_table[k] |= ormask;
        andmask >>= 1;
        ormask >>= 1;
    }
}

/* random_raw (3bf9:0099): one R250 step.  BYTE-EXACT. */
unsigned int random_raw(void)
{
    int k2;
    unsigned int r;

    if (g_random_index >= 147)
        k2 = g_random_index - 147;
    else
        k2 = g_random_index + 103;
    r = g_rand_table[g_random_index] ^ g_rand_table[k2];
    g_rand_table[g_random_index] = r;
    if (g_random_index >= 249)
        g_random_index = 0;
    else
        g_random_index++;
    return r;
}

/* random_unit (3bf9:00f7): an R250 step scaled to the range 0.0 .. 1.0.
 * The step is inlined (not a call to random_raw). BYTE-EXACT. */
double random_unit(void)
{
    int k2;
    unsigned int r;

    if (g_random_index >= 147)
        k2 = g_random_index - 147;
    else
        k2 = g_random_index + 103;
    r = g_rand_table[g_random_index] ^ g_rand_table[k2];
    g_rand_table[g_random_index] = r;
    if (g_random_index >= 249)
        g_random_index = 0;
    else
        g_random_index++;
    return r / 65535.0f;
}

/* pick_weighted (3bf9:0165): pick an index 0..n-1 with probability given by
 * the weights w[] (which must sum to 1; see normalize_weights).  BYTE-EXACT.
 *
 * Bug (documented, preserved): i is incremented after the subtraction, so the
 * returned index is one past the bucket actually chosen. Only moron_buy uses
 * this, which is why the Moron buys the wrong items. */
int pick_weighted(int n, double *w)
{
    int i;
    double remaining;

    i = 0;
    remaining = rand() / 32767.0f;
    while (remaining > 0.0 && i < n) {
        remaining -= *w++;
        i++;
    }
    if (i >= n)
        i = n - 1;
    return i;
}

/* normalize_weights (3bf9:01d5): scale w[0..n-1] so they sum to 1.  If the
 * sum is not positive, w[0] is set to 1 instead (when n > 0).  BYTE-EXACT. */
void normalize_weights(int n, double *w)
{
    int i;
    double sum;

    sum = 0.0;
    for (i = 0; i < n; i++)
        sum += w[i];
    if (sum > 0.0) {
        sum = 1.0 / sum;
        for (i = 0; i < n; i++)
            w[i] = w[i] * sum;
    } else if (n > 0) {
        w[0] = 1.0;
    }
    return;
}
