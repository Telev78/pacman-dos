/* NETRANDOM.H - generateur pseudo-aleatoire identique a System.Random(seed) de .NET
   (algorithme soustractif de Knuth), pour que les fantomes effrayes suivent les memes
   parcours que dans le projet .NET de reference. */
#ifndef PM_NETRANDOM_H
#define PM_NETRANDOM_H
#include "pmtypes.h"

class NetRandom {
public:
    void seed(long seed_value);
    long next_raw();            /* equivalent de Random.Next() : 0 .. 2147483646 */
    u8   next4();               /* equivalent de Random.Next(0, 4) : 0 .. 3 */
    long next_range(long lo, long hi_excl);   /* lo .. hi_excl-1 (distribution simple, non reproduite a l'identique) */

private:
    long seed_array_[56];
    int  inext_, inextp_;
};

#endif
