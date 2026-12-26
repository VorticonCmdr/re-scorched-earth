/* bigint.cpp -- numbers of any size, for cash and scores (Ghidra segment 1af7).
 *
 *     BCC -c -ml -N -v -vi bigint.cpp
 *
 * A number is an array of words in two's complement, the highest word first.
 * The division follows Knuth's algorithm D.
 */
#include <mem.h>
#include <stdio.h>
#include <stdlib.h>
#include "bigint.h"

#define SIGN(word)  (((word) & 0x8000) ? 1 : 0)
#define FILL(word)  (((word) & 0x8000) ? 0xffff : 0)
#define HIGH(sum)   (((sum) >> 16) ? 1 : 0)

/* bigint_init (1af7:0000) */
arbint::arbint()
{
    d = new BigDigits;
    d->size = 1;
    d->refs = 1;
    d->digit = new unsigned[1];
    d->digit[0] = 0;
}

/* bigint_copy (1af7:0089) */
arbint::arbint(const arbint &src)
{
    src.d->refs++;
    d = src.d;
}

/* bigint_free (1af7:00e3) */
arbint::~arbint()
{
    if (--d->refs == 0) {
        delete d->digit;
        delete d;
    }
}

/* bigint_assign (1af7:0153) */
arbint &arbint::operator=(const arbint &src)
{
    src.d->refs++;
    if (--d->refs == 0) {
        delete d->digit;
        delete d;
    }
    d = src.d;
    return *this;
}

/* bigint_from_long (1af7:01bc) */
arbint::arbint(long value)
{
    unsigned word[2];
    int i = 0;

    for (i = 1; i >= 0; i--) {
        word[i] = (unsigned)value;
        value = (unsigned long)value >> 16;
    }
    i = 0;
    if (word[0] & 0x8000) {
        if (word[0] == 0xffff && (word[1] & 0x8000))
            i++;
    } else if (word[0] == 0 && !(word[1] & 0x8000))
        i++;
    d = new BigDigits;
    d->refs = 1;
    d->size = 2 - i;
    d->digit = new unsigned[d->size];
    memcpy(d->digit, word + i, d->size * 2);
}

/* bigint_set_long (1af7:02c4) */
arbint &arbint::operator=(long value)
{
    unsigned word[2];
    int i = 0;
    int n;

    for (i = 1; i >= 0; i--) {
        word[i] = (unsigned)value;
        value = (unsigned long)value >> 16;
    }
    i = 0;
    if (word[0] & 0x8000) {
        if (word[0] == 0xffff && (word[1] & 0x8000))
            i++;
    } else if (word[0] == 0 && !(word[1] & 0x8000))
        i++;
    n = 2 - i;
    if (d->refs > 1) {
        d->refs--;
        d = new BigDigits;
        d->refs = 1;
        d->size = n;
        d->digit = new unsigned[d->size];
    } else if (d->size != n) {
        delete d->digit;
        d->size = n;
        d->digit = new unsigned[n];
    }
    memcpy(d->digit, word + i, d->size * 2);
    return *this;
}

/* bigint_debug_print (1af7:0436) */
void bigint_debug_print(const arbint &a)
{
    arbint x = bigint_clone(a);

    if (is_negative(a)) {
        x = -a;
        printf("-");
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
    printf("%u", *p);
    while (p-- > start)
        printf("%4.4u", *p);
    delete start;
    return;
}

/* bigint_clone (1af7:0652) */
arbint bigint_clone(const arbint &a)
{
    int n = a.d->size;
    unsigned *p = new unsigned[n];

    memcpy(p, a.d->digit, n * 2);
    arbint result(p, n);
    return result;
}

/* bigint_from_digits (1af7:0705) */
arbint::arbint(unsigned *digit, int size)
{
    int skip, next;
    unsigned last;

    d = new BigDigits;
    skip = 0;
    next = 1;
    if (digit[0] & 0x8000) {
        last = digit[size - 1];
        digit[size - 1] = 0x8000;
        while (digit[skip] == 0xffff && (digit[next] & 0x8000)) {
            skip++;
            next++;
        }
        digit[size - 1] = last;
    } else {
        unsigned last = digit[size - 1];

        if (last == 0)
            digit[size - 1] = 1;
        while (digit[skip] == 0 && !(digit[next] & 0x8000)) {
            skip++;
            next++;
        }
        digit[size - 1] = last;
    }
    d->size = size - skip;
    d->refs = 1;
    if (skip == 0)
        d->digit = digit;
    else {
        d->digit = new unsigned[d->size];
        memcpy(d->digit, digit + skip, d->size * 2);
        delete digit;
    }
}

/* bigint_negate (1af7:08f4) */
arbint operator-(const arbint &a)
{
    int n = a.d->size;
    int size = n + SIGN(a.d->digit[0]);
    unsigned *p = new unsigned[size];
    unsigned *digit = a.d->digit;
    unsigned long carry = 1;
    int i = n - 1;
    int k = size - 1;

    for (; i >= 0; i--, k--) {
        unsigned word = ~digit[i];
        unsigned long sum = word + carry;

        p[k] = (unsigned)sum;
        carry = HIGH(sum);
    }
    if (k == 0)
        p[0] = carry ? 0xffff : 0;
    arbint result(p, size);
    return result;
}

/* bigint_add (1af7:0b3a) */
arbint operator+(const arbint &a, const arbint &b)
{
    if (is_negative(a)) {
        if (is_negative(b))
            return -(-a + -b);
        else
            return b - -a;
    }
    if (is_negative(b))
        return a - -b;
    int na = a.d->size;
    int nb = b.d->size;
    int size = max(na, nb) + 1;
    unsigned *p = new unsigned[size];
    unsigned *da = a.d->digit;
    unsigned *db = b.d->digit;
    unsigned long carry = 0;
    int i = na - 1;
    int j = nb - 1;
    int k = size - 1;

    for (; i >= 0 && j >= 0; i--, j--, k--) {
        unsigned long sum = (unsigned long)da[i] + db[j] + carry;

        p[k] = (unsigned)sum;
        carry = HIGH(sum);
    }
    if (i >= 0) {
        while (carry != 0 && i >= 0) {
            unsigned long sum = da[i];

            sum += carry;
            p[k] = (unsigned)sum;
            carry = HIGH(sum);
            i--;
            k--;
        }
        while (i >= 0) {
            p[k] = da[i];
            i--;
            k--;
        }
        if (k >= 0) {
            unsigned fill = FILL(p[k + 1]);

            do {
                p[k] = fill;
                k--;
            } while (k >= 0);
        }
    } else if (j >= 0) {
        while (carry != 0 && j >= 0) {
            unsigned long sum = db[j];

            sum += carry;
            p[k] = (unsigned)sum;
            carry = HIGH(sum);
            j--;
            k--;
        }
        while (j >= 0) {
            p[k] = db[j];
            j--;
            k--;
        }
        if (k >= 0) {
            unsigned fill = FILL(p[k + 1]);

            do {
                p[k] = fill;
                k--;
            } while (k >= 0);
        }
    } else {
        unsigned fill = (carry != 0 && (p[k + 1] & 0x8000)) ? 0xffff : 0;

        while (k >= 0) {
            p[k] = fill;
            k--;
        }
    }
    arbint result(p, size);
    return result;
}

/* bigint_sub (1af7:1008): a + ~b + 1 */
arbint operator-(const arbint &a, const arbint &b)
{
    int na = a.d->size;
    int nb = b.d->size;
    int size = max(na, nb) + 1;
    unsigned *p = new unsigned[size];
    unsigned *da = a.d->digit;
    unsigned *db = b.d->digit;
    unsigned long carry = 1;
    int i = na - 1;
    int j = nb - 1;
    int k = size - 1;

    for (; i >= 0 && j >= 0; i--, j--, k--) {
        unsigned long sum = da[i];
        unsigned word = ~db[j];

        sum += word;
        sum += carry;
        p[k] = (unsigned)sum;
        carry = HIGH(sum);
    }
    if (i >= 0) {
        while (i >= 0) {
            unsigned word = 0xffff;
            unsigned long sum = (unsigned long)da[i] + word + carry;

            p[k] = (unsigned)sum;
            carry = HIGH(sum);
            i--;
            k--;
        }
        if (k >= 0) {
            unsigned fill = FILL(p[k + 1]);

            do {
                p[k] = fill;
                k--;
            } while (k >= 0);
        }
    } else if (j >= 0) {
        while (carry != 0 && j >= 0) {
            unsigned word = ~db[j];
            unsigned long sum = carry;

            sum += word;
            p[k] = (unsigned)sum;
            carry = HIGH(sum);
            j--;
            k--;
        }
        while (j >= 0) {
            p[k] = ~db[j];
            j--;
            k--;
        }
        if (k >= 0) {
            unsigned fill = FILL(p[k + 1]);

            do {
                p[k] = fill;
                k--;
            } while (k >= 0);
        }
    } else {
        unsigned fill = FILL(p[k + 1]);

        while (k >= 0) {
            p[k] = fill;
            k--;
        }
    }
    arbint result(p, size);
    return result;
}

/* bigint_mul (1af7:13cc) */
arbint operator*(const arbint &a, const arbint &b)
{
    int sign_a = SIGN(a.d->digit[0]);
    int sign_b = SIGN(b.d->digit[0]);
    arbint x(bigint_clone(a));
    if (sign_a)
        x = -a;
    arbint y(bigint_clone(b));
    if (sign_b)
        y = -b;
    int negative = (sign_a != sign_b) ? 1 : 0;
    int nx = x.d->size;
    int ny = y.d->size;
    int size = nx + ny + 1;
    unsigned *p = new unsigned[size];
    unsigned *dx = x.d->digit;
    unsigned *dy = y.d->digit;
    int j;

    memset(p, 0, size * 2);
    for (j = ny - 1; j >= 0; j--) {
        if (dy[j] == 0)
            p[j] = 0;
        else {
            unsigned long factor = dy[j];
            unsigned long carry = 0;
            int i = nx - 1;
            int k = i + j + 2;

            for (; i >= 0; i--, k--) {
                unsigned long sum = factor * dx[i] + p[k] + carry;

                p[k] = (unsigned)sum;
                carry = sum >> 16;
            }
            p[j + 1] = (unsigned)carry;
        }
    }
    arbint result(p, size);
    if (negative)
        return -result;
    return result;
}

/* bigint_compare_digits (1af7:16ed) */
int bigint_compare_digits(unsigned *a, unsigned *b, int n)
{
    if (a != b)
        while (--n >= 0)
            if (*a++ != *b++)
                return a[-1] > b[-1] ? 1 : -1;
    return 0;
}

/* bigint_divmod (1af7:1874) */
void bigint_divmod(const arbint &a, const arbint &b, arbint &q, arbint &r)
{
    int sign_a = SIGN(a.d->digit[0]);
    int sign_b = SIGN(b.d->digit[0]);
    arbint x(bigint_clone(a));
    if (sign_a)
        x = -a;
    arbint y(bigint_clone(b));
    if (sign_b)
        y = -b;
    int r_negative = sign_a;
    int q_negative = (sign_a != sign_b) ? 1 : 0;
    unsigned *dx = x.d->digit;
    unsigned *dy = y.d->digit;
    int nx = x.d->size;
    int ny = y.d->size;
    int m = nx - ny;

    if (ny == 1) {
        if (dy[0] == 0)
            q = r = bigint_clone(x);
        else {
            unsigned *dq = new unsigned[nx];
            unsigned long rest = 0;
            unsigned divisor = dy[0];

            for (int i = 0; i < nx; i++) {
                unsigned long value = dx[i] + (rest << 16);
                unsigned digit = (unsigned)(value / divisor);

                dq[i] = digit;
                rest = value - (unsigned long)divisor * digit;
            }
            arbint result(dq, nx);
            if (q_negative)
                q = -result;
            else
                q = result;
            if (r_negative)
                r = -(long)rest;
            else
                r = (long)rest;
        }
        return;
    }
    if (nx < ny) {
        q = 0L;
        if (r_negative)
            r = -x;
        else
            r = x;
        return;
    }
    if (nx == ny) {
        int i = bigint_compare_digits(dx, dy, nx);
        if (i < 0) {
            q = 0L;
            if (r_negative)
                r = -x;
            else
                r = bigint_clone(x);
            return;
        }
        if (i == 0) {
            if (q_negative)
                q = -1L;
            else
                q = 1L;
            return;
        }
    }
    while (dx[0] == 0 && nx > 1) {
        dx++;
        nx--;
    }
    while (dy[0] == 0 && ny > 1) {
        dy++;
        ny--;
    }
    m = nx - ny;

    /* scale both, so that the highest bit of the divisor is set */
    unsigned scale = (unsigned)(0x10000UL / (unsigned)(dy[0] + 1));
    unsigned *source_x = dx;
    unsigned carry;

    dx = new unsigned[nx + 1];
    if (scale == 1) {
        dx[0] = 0;
        memcpy(dx + 1, source_x, m * ny * 2);
    } else {
        carry = 0;
        int i, j;

        for (j = nx - 1, i = nx; i > 0; j--, i--) {
            unsigned long value = (unsigned long)source_x[j] * scale + carry;

            dx[i] = (unsigned)value;
            carry = (unsigned)(value >> 16);
        }
        dx[i] = carry;
    }
    unsigned *source_y = dy;
    dy = new unsigned[ny];
    if (scale == 1)
        memcpy(dy, source_y, ny * 2);
    else {
        carry = 0;
        int i, j;

        for (j = ny - 1, i = ny - 1; i >= 0; j--, i--) {
            unsigned long value = (unsigned long)source_y[j] * scale + carry;

            dy[i] = (unsigned)value;
            carry = (unsigned)(value >> 16);
        }
    }

    unsigned y1 = dy[0];
    unsigned y2 = dy[1];
    unsigned *dq = new unsigned[m + 1];
    unsigned *product = new unsigned[ny + 1];
    int pos;

    for (pos = 0; pos <= m; pos++) {
        unsigned long guess;

        if (dx[pos] == y1)
            guess = 0xffff;
        else
            guess = (((unsigned long)dx[pos] << 16) + dx[pos + 1]) / y1;
        unsigned long x0 = dx[pos];
        unsigned long x1 = dx[pos + 1];
        unsigned long x2 = dx[pos + 2];
        int k, j, borrow, to;

        for (;;) {
            unsigned long rest = (x0 << 16) + x1;

            rest -= guess * y1;
            if (rest >> 16)
                break;
            rest *= 0x10000L;
            rest += x2;
            if (guess * y2 <= rest)
                break;
            guess--;
        }
        carry = 0;
        for (k = ny, j = ny - 1; j >= 0; j--, k--) {
            unsigned long value = guess * dy[j] + carry;

            product[k] = (unsigned)value;
            carry = (unsigned)(value >> 16);
        }
        product[0] = carry;
        borrow = 0;
        for (to = pos + ny, k = ny; k >= 0; k--, to--) {
            unsigned long value = (unsigned long)dx[to] - product[k] - borrow;

            dx[to] = (unsigned)value;
            borrow = HIGH(value);
        }
        dq[pos] = (unsigned)guess;
        if (borrow != 0) {              /* one too many: add it back */
            carry = 0;
            for (to = pos + ny, j = ny - 1; j >= 0; j--, to--) {
                unsigned long value = (unsigned long)dx[to] + dy[j] + carry;

                dx[to] = (unsigned)value;
                carry = (unsigned)(value >> 16);
            }
            dx[pos] += carry;
            dq[pos]--;
        }
    }
    arbint quotient(dq, m + 1);
    if (q_negative)
        q = -quotient;
    else
        q = quotient;

    unsigned *dr = new unsigned[ny];
    if (scale == 1)
        memcpy(dr, dx + (m + 1), ny * 2);
    else {
        unsigned long rest = 0;
        int k = 0;

        for (int i = m + 1; i <= nx; i++, k++) {
            unsigned long value = dx[i] + (rest << 16);
            unsigned digit = (unsigned)(value / scale);

            dr[k] = digit;
            rest = value - (unsigned long)scale * digit;
        }
    }
    arbint remainder(dr, ny);
    if (r_negative)
        r = -remainder;
    else
        r = remainder;
    delete dx;
    delete dy;
    delete product;
}

/* bigint_mod (1af7:2430) */
arbint operator%(const arbint &a, const arbint &b)
{
    arbint q, r;

    bigint_divmod(a, b, q, r);
    return r;
}

/* bigint_div (1af7:2526) */
arbint operator/(const arbint &a, const arbint &b)
{
    arbint q, r;

    bigint_divmod(a, b, q, r);
    return q;
}

/* bigint_less (1af7:25c9) */
int operator<(const arbint &a, const arbint &b)
{
    int sign_a = SIGN(a.d->digit[0]);
    int sign_b = SIGN(b.d->digit[0]);

    if (sign_a && !sign_b)
        return 1;
    if (!sign_a && sign_b)
        return 0;
    int na = a.d->size;
    int nb = b.d->size;

    if (!SIGN(a.d->digit[0])) {
        if (na < nb)
            return 1;
        if (na > nb)
            return 0;
        if (bigint_compare_digits(a.d->digit, b.d->digit, na) < 0)
            return 1;
        return 0;
    }
    if (na > nb)
        return 1;
    if (na < nb)
        return 0;
    if (bigint_compare_digits(a.d->digit, b.d->digit, na) > 0)
        return 1;
    return 0;
}

/* bigint_greater (1af7:26d0) */
int operator>(const arbint &a, const arbint &b)
{
    int sign_a = SIGN(a.d->digit[0]);
    int sign_b = SIGN(b.d->digit[0]);

    if (sign_a && !sign_b)
        return 0;
    if (!sign_a && sign_b)
        return 1;
    int na = a.d->size;
    int nb = b.d->size;

    if (!SIGN(a.d->digit[0])) {
        if (na < nb)
            return 0;
        if (na > nb)
            return 1;
        if (bigint_compare_digits(a.d->digit, b.d->digit, na) > 0)
            return 1;
        return 0;
    }
    if (na > nb)
        return 0;
    if (na < nb)
        return 1;
    if (bigint_compare_digits(a.d->digit, b.d->digit, na) < 0)
        return 1;
    return 0;
}

/* bigint_to_int (1af7:27d8) */
int bigint_to_int(const arbint &a)
{
    if (a.d->size == 1)
        return a.d->digit[0];
    if (is_negative(a))
        return 0x8000;
    return 0x7fff;
}

/* bigint_to_long (1af7:2827) */
long bigint_to_long(const arbint &a)
{
    if (a.d->size == 1)
        return a.d->digit[0];
    else if (a.d->size == 2) {
        long value;
        unsigned *p = (unsigned *)&value;

        p[1] = a.d->digit[0];
        p[0] = a.d->digit[1];
        return value;
    }
    if (is_negative(a))
        return 0x80000000L;
    return 0x7fffffffL;
}
