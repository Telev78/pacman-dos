/* NETRAND.H - generateur pseudo-aleatoire deterministe (algorithme soustractif de Knuth, celui de
   System.Random) : une meme graine redonne toujours les memes parcours aux fantomes effrayes. */
#ifndef PM_NETRANDOM_H
#define PM_NETRANDOM_H
#include "pmtypes.h"

class NetRandom {
public:
    /* initialise la suite avec une graine */
    void seed(long seed_value);
    long next_raw();            /* valeur brute : 0 .. 2147483646 */
    u8   next4();               /* 0 .. 3 */
    long next_range(long lo, long hi_excl);   /* lo .. hi_excl-1 (distribution simple, non reproduite a l'identique) */

private:
    long seed_array_[56];
    int  inext_, inextp_;
};

#endif
