/* fltcon.h - shared by fltcon.c and fltlex.c (see fltcon.c) */

#ifdef DOFLOATS
#define MLEN 12                 /* bytes in a working number */

void fltshl(char *);
int  fltshr(char *);
int  fltnorm(char *, int);
int  fltzero(char *);
void fltpack(char *, int, int, int, char *);
int  fltunpk(char *, char *);
int  fltsign(char *);
#endif
