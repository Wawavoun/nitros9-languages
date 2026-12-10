/* fltcon.c - floating constants, converted with integer arithmetic only.
 *
 * The compiler used `double` sums for this.  On OS-9 they need the MC6839
 * module FPO9, one 8 KB block of the 64 KB map.  Each pass takes 5 blocks and
 * needs more than one for data, so there may be no room for it (#207).
 *
 * A number is worked on as a MLEN-byte big-endian integer m[] and a binary
 * exponent: value = m * 2^e.  Results are IEEE, rounded to nearest, in the
 * host's byte order.  Lost low bits are kept in the last bit of m ("sticky"),
 * so that the final rounding sees them.  fltlex.c has the part that only the
 * first pass needs.
 */

#include "cj.h"
#include "fltcon.h"

#ifdef DOFLOATS

/* one bit left */
void fltshl(register char *m)
{
    register int i, c;

    c = 0;
    for (i = MLEN - 1; i >= 0; --i) {
        c |= (m[i] & 0xff) << 1;
        m[i] = c;
        c >>= 8;
    }
}

/* one bit right, returns the bit lost */
int fltshr(register char *m)
{
    register int i, c;

    c = 0;
    for (i = 0; i < MLEN; i++) {
        c |= m[i] & 0xff;
        m[i] = c >> 1;
        c = (c & 1) << 8;
    }
    return c;
}

/* shift until the top bit is set, returns the new exponent; m is not 0 */
int fltnorm(register char *m, int e)
{
    while ((m[0] & 0x80) == 0) {
        fltshl(m);
        --e;
    }
    return e;
}

int fltzero(register char *m)
{
    register int i;

    for (i = 0; i < MLEN; i++) if (m[i]) return 0;
    return 1;
}

/* +-m * 2^e -> float (size 4) or double (size 8) at out */
void fltpack(register char *m, int e, int sign, int size, char *out)
{
    register int i;
    int n, top;

    top = 0;
    if (!fltzero(m)) {
        e = fltnorm(m,e) + MLEN * 8 - 1 + (size == 8 ? 1023 : 127);
        n = size == 8 ? 11 : 8;         /* sign and exponent field */
        if (e <= 0) {                   /* denormal */
            n += 1 - e;
            if (n > MLEN * 8) n = MLEN * 8;
            e = 1;
        }
        while (n--) if (fltshr(m)) m[MLEN-1] |= 1;

        n = m[size] & 0x7f;             /* round to nearest, ties to even */
        for (i = size + 1; i < MLEN; i++) n |= m[i] & 0xff;
        if ((m[size] & 0x80) && (n || (m[size-1] & 1)))
            for (i = size - 1; i >= 0 && (m[i] = m[i] + 1) == 0; --i) ;

        if (e >= (size == 8 ? 2047 : 255)) {    /* infinity */
            for (i = 0; i < size; i++) m[i] = 0;
            e = size == 8 ? 2048 : 256;
        }
        /* m has the leading 1 in the exponent field, so add one less */
        top = ((m[0] & 0xff) << 8) + (m[1] & 0xff) + ((e - 1) << (size == 8 ? 4 : 7));
    }
    m[0] = (top >> 8) & 0x7f;
    if (sign) m[0] |= 0x80;
    m[1] = top;
    n = hostbig();
    for (i = 0; i < size; i++) out[n ? i : size - 1 - i] = m[i];
}

/* double -> m, returns the exponent; the sign is not looked at */
int fltunpk(char *d, register char *m)
{
    register int i;
    int n;

    n = hostbig();
    for (i = 0; i < MLEN; i++) m[i] = 0;
    for (i = 0; i < 8; i++) m[i] = d[n ? i : 7 - i];
    n = ((m[0] & 0x7f) << 4) | ((m[1] >> 4) & 0x0f);
    m[0] = 0;
    m[1] &= 0x0f;
    if (n) m[1] |= 0x10;
    else   n = 1;
    return n - 1075 - (MLEN - 8) * 8;
}

int fltsign(char *d)
{
    return d[hostbig() ? 0 : 7] & 0x80;
}

void fltltod(long v, DBLETYPE *out)
{
    char m[MLEN];
    register int i;
    int sign;

    if (sign = v < 0) v = -v;
    for (i = MLEN - 1; i >= 0; --i) {
        m[i] = MLEN - i <= sizeof(long) ? (int) v & 0xff : 0;
        v >>= 8;
    }
    fltpack(m,0,sign,8,(char *) out);
}

long fltdtol(DBLETYPE *d)               /* truncates, as a cast does */
{
    char m[MLEN];
    register int i, e;
    long v;

    e = fltunpk((char *) d,m);
    if (e < -(MLEN * 8)) e = -(MLEN * 8);
    for (; e < 0; e++) fltshr(m);
    for (; e > 0; --e) fltshl(m);
    v = 0;
    for (i = MLEN - sizeof(long); i < MLEN; i++) v = (v << 8) | (m[i] & 0xff);
    return fltsign((char *) d) ? -v : v;
}

void fltneg(DBLETYPE *d)
{
    ((char *) d)[hostbig() ? 0 : 7] ^= 0x80;
}
#endif
