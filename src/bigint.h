/* bigint.h -- the big-number class used for money and scores.
 * One far pointer to a shared, reference-counted digit record. */
struct BigDigits {
    int far *digit;             /* +0: little-endian words, two's complement */
    int  size;                  /* +4: words */
    int  refs;                  /* +6 */
};

class BigInt {
public:
    BigDigits far *d;

    BigInt();                               /* 1af7:0000 */
    BigInt(const BigInt &src);              /* 1af7:0089 */
    ~BigInt();                              /* 1af7:00e3 */
    BigInt &operator=(const BigInt &src);   /* 1af7:0153 */
    BigInt(long value);                     /* 1af7:01bc */
    BigInt &operator=(long value);          /* 1af7:02c4 */
};

BigInt operator-(const BigInt &a, const BigInt &b);     /* 1af7:1008 */
BigInt operator+(const BigInt &a, const BigInt &b);     /* 1af7:0b3a */
BigInt operator*(const BigInt &a, const BigInt &b);     /* 1af7:13cc */
BigInt operator/(const BigInt &a, const BigInt &b);     /* 1af7:2526 */
int operator<(const BigInt &a, const BigInt &b);        /* 1af7:25c9 */
int operator>(const BigInt &a, const BigInt &b);        /* 1af7:26d0 */
int to_int(const BigInt &a);                            /* 1af7:27d8 */
char *bigint_to_string(const BigInt &a);                /* 1aa8:003b */
extern "C" int memcmp(const void *a, const void *b, unsigned n);

inline int operator==(const BigInt &a, const BigInt &b)
{
    return a.d->size == b.d->size
        && memcmp(a.d->digit, b.d->digit, a.d->size * 2) == 0;
}

inline int operator!=(const BigInt &a, const BigInt &b)
{
    return a.d->size != b.d->size
        || memcmp(a.d->digit, b.d->digit, a.d->size * 2) != 0;
}

inline int operator>=(const BigInt &a, const BigInt &b)
{
    return !(a < b);
}

/* Inline, but they need a temporary object, so they are compiled out of line.
 * Every module that uses one gets its exception table; the linker keeps one
 * copy of the code, behind the first module (cash.cpp, 2089). */
inline BigInt operator+=(BigInt &a, const BigInt &b)    /* 2089:090a */
{
    a = a + b;
    return a;
}

inline BigInt operator*=(BigInt &a, const BigInt &b)    /* 2089:0991 */
{
    a = a * b;
    return a;
}

inline BigInt operator/=(BigInt &a, const BigInt &b)    /* 2089:0a18 */
{
    a = a / b;
    return a;
}
