/* bigint.h -- the big-number class used for money and scores.
 * One far pointer to a shared, reference-counted digit record. */
struct BigDigits {
    unsigned far *digit;        /* +0: words in two's complement, highest first */
    int  size;                  /* +4: words */
    int  refs;                  /* +6 */
};

class arbint {
public:
    BigDigits far *d;

    arbint();                               /* 1af7:0000 */
    arbint(const arbint &src);              /* 1af7:0089 */
    ~arbint();                              /* 1af7:00e3 */
    arbint &operator=(const arbint &src);   /* 1af7:0153 */
    arbint(long value);                     /* 1af7:01bc */
    arbint &operator=(long value);          /* 1af7:02c4 */
    arbint(unsigned *digit, int size);      /* 1af7:0705: takes over the array */
};

arbint bigint_clone(const arbint &a);                   /* 1af7:0652 */
arbint operator-(const arbint &a);                      /* 1af7:08f4 */

arbint operator-(const arbint &a, const arbint &b);     /* 1af7:1008 */
arbint operator+(const arbint &a, const arbint &b);     /* 1af7:0b3a */
arbint operator*(const arbint &a, const arbint &b);     /* 1af7:13cc */
arbint operator%(const arbint &a, const arbint &b);     /* 1af7:2430 */
arbint operator/(const arbint &a, const arbint &b);     /* 1af7:2526 */
int operator<(const arbint &a, const arbint &b);        /* 1af7:25c9 */
int operator>(const arbint &a, const arbint &b);        /* 1af7:26d0 */
int bigint_to_int(const arbint &a);                            /* 1af7:27d8 */
long bigint_to_long(const arbint &a);                          /* 1af7:2827 */
char *bigint_to_string(const arbint &a);                /* 1aa8:003b */
extern "C" int memcmp(const void *a, const void *b, unsigned n);

inline char is_negative(const arbint &a)
{
    return (a.d->digit[0] & 0x8000) ? '\1' : '\0';
}

inline int operator==(const arbint &a, const arbint &b)
{
    return a.d->size == b.d->size
        && memcmp(a.d->digit, b.d->digit, a.d->size * 2) == 0;
}

inline int operator!=(const arbint &a, const arbint &b)
{
    return a.d->size != b.d->size
        || memcmp(a.d->digit, b.d->digit, a.d->size * 2) != 0;
}

inline int operator>=(const arbint &a, const arbint &b)
{
    return !(a < b);
}

/* Inline, but they need a temporary object, so they are compiled out of line.
 * Every module that uses one gets its exception table; the linker keeps one
 * copy of the code, behind the first module (cash.cpp, 2089). */
inline arbint operator+=(arbint &a, const arbint &b)    /* 2089:090a */
{
    a = a + b;
    return a;
}

inline arbint operator*=(arbint &a, const arbint &b)    /* 2089:0991 */
{
    a = a * b;
    return a;
}

inline arbint operator/=(arbint &a, const arbint &b)    /* 2089:0a18 */
{
    a = a / b;
    return a;
}
