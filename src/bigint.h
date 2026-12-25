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
};

BigInt operator-(const BigInt &a, const BigInt &b);     /* 1af7:1008 */
int operator<(const BigInt &a, const BigInt &b);        /* 1af7:25c9 */
int operator>(const BigInt &a, const BigInt &b);        /* 1af7:26d0 */
int to_int(const BigInt &a);                            /* 1af7:27d8 */
char *bigint_to_string(const BigInt &a);                /* 1aa8:003b */
