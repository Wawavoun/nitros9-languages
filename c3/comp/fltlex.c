/* fltlex.c - floating constants as the scanner and the initialisers need them
 * (pass 1 only), with integer arithmetic; see fltcon.c.
 */

#include "cj.h"
#include "fltcon.h"

#ifdef DOFLOATS

/* the 8-byte big-endian integer at n, times (up) or divided by 10^pow */
void fltdec(char *n, int pow, int up, DBLETYPE *out)
{
    char m[MLEN];
    register int i, c;
    int e;

    for (i = 0; i < MLEN; i++) m[i] = i < MLEN - 8 ? 0 : n[i - (MLEN - 8)];
    e = 0;
    if (!fltzero(m))
        while (pow--) {
            e = fltnorm(m,e);
            c = 0;
            if (up) {
                for (i = 0; i < 4; i++) if (fltshr(m)) m[MLEN-1] |= 1;
                e += 4;
                for (i = MLEN - 1; i >= 0; --i) {
                    c += (m[i] & 0xff) * 10;
                    m[i] = c;
                    c >>= 8;
                }
            } else {
                for (i = 0; i < MLEN; i++) {
                    c = (c << 8) | (m[i] & 0xff);
                    m[i] = c / 10;
                    c %= 10;
                }
                if (c) m[MLEN-1] |= 1;
            }
        }
    fltpack(m,e,0,8,(char *) out);
}

void fltdtof(DBLETYPE *d, FLOATYPE *out)        /* may be the same address */
{
    char m[MLEN];
    int e, sign;

    sign = fltsign((char *) d);
    e = fltunpk((char *) d,m);
    fltpack(m,e,sign,4,(char *) out);
}

void fltcpy(char *to, char *from)       /* no helper from fpwrap.a needed */
{
    register int i;

    for (i = 0; i < DOUBLESIZE; i++) to[i] = from[i];
}
#endif
