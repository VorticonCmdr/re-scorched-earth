/* bigintio.cpp -- text and file forms of the big numbers (Ghidra segment 1aa8).
 *
 *     BCC -c -ml -N -v -vi bigintio.cpp
 */
#include <stdio.h>
#include <string.h>
#include "bigint.h"

static char g_number_text[524];         /* 0xca82 */

/* bigint_to_string (1aa8:003b): with commas, or as 1.2e30 if it is long */
char *bigint_to_string(const arbint &a)
{
    arbint x = bigint_clone(a);
    char part[10];
    int i, group;
    int pos;
    char text[40];

    g_number_text[0] = text[0] = 0;
    if (is_negative(a)) {
        x = -a;
        strcat(g_number_text, "-");
    }
    const unsigned base = 10000;
    unsigned *p = new unsigned[(unsigned)(((unsigned long)x.d->size << 16) / base)];
    unsigned *start = p;
    unsigned *digit = x.d->digit;
    int n = x.d->size;

    for (;;) {
        unsigned long rest = 0;
        int i;

        for (i = 0; i < n; i++) {
            unsigned long value = digit[i] + (rest << 16);
            unsigned quotient = (unsigned)(value / base);

            digit[i] = quotient;
            rest = value - quotient * base;
        }
        *p = (unsigned)rest;
        p++;
        int done = 1;
        for (i = 0; i < n; i++)
            if (digit[i] != 0) {
                done = 0;
                break;
            }
        if (done)
            break;
    }
    p--;
    sprintf(part, "%u", *p);
    strcat(text, part);
    if (p - start > 1) {
        int exponent = (int)(p - start) * 4 + strlen(text) - 1;

        if (p > start) {
            sprintf(part, "%4.4u", *p);
            strcat(text, part);
        }
        delete start;
        pos = strlen(g_number_text);
        sprintf(g_number_text + pos, "%c.%ce%d", text[0], text[1], exponent);
        return g_number_text;
    }
    while (p-- > start) {
        sprintf(part, "%4.4u", *p);
        strcat(text, part);
    }
    group = strlen(text) % 3;
    pos = strlen(g_number_text);
    for (i = 0; text[i] != 0; pos++, i++) {
        g_number_text[pos] = text[i];
        if (--group == 0 && text[i + 1] != 0) {
            group = 3;
            pos++;
            g_number_text[pos] = ',';
        } else if (group < 0)
            group = 2;
    }
    g_number_text[pos] = 0;
    delete start;
    return g_number_text;
}

/* bigint_write (1aa8:039d) */
void bigint_write(const arbint &a, FILE *f)
{
    fwrite(&a.d->size, 2, 1, f);
    fwrite(a.d->digit, 2, a.d->size, f);
    return;
}

/* bigint_read (1aa8:0413) */
void bigint_read(arbint &a, FILE *f)
{
    int size;

    fread(&size, 2, 1, f);
    unsigned *digit = new unsigned[size];
    fread(digit, 2, size, f);
    arbint result(digit, size);
    a = result;
    return;
}
