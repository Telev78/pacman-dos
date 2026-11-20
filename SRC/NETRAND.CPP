/* NETRANDOM.CPP - voir NETRANDOM.H. Tout en "long" (32 bits) : int fait 16 bits sous Borland. */
#include "netrand.h"

#define MBIG  2147483647L
#define MSEED 161803398L

/* Initialise la suite pseudo-aleatoire avec la graine donnee (algorithme de Knuth de System.Random). */
void NetRandom::seed(long seed_value)
{
    long mj, mk, subtraction;
    int i, ii, k;

    subtraction = (seed_value < 0) ? -seed_value : seed_value;
    mj = MSEED - subtraction;
    seed_array_[55] = mj;
    mk = 1;
    for (i = 1; i < 55; i++) {
        ii = (int)((21L * i) % 55L);
        seed_array_[ii] = mk;
        mk = mj - mk;
        if (mk < 0) mk += MBIG;
        mj = seed_array_[ii];
    }
    for (k = 1; k < 5; k++) {
        for (i = 1; i < 56; i++) {
            seed_array_[i] -= seed_array_[1 + (i + 30) % 55];
            if (seed_array_[i] < 0) seed_array_[i] += MBIG;
        }
    }
    inext_ = 0;
    inextp_ = 21;
}

/* Valeur brute suivante, entre 0 et 2^31 - 2. */
long NetRandom::next_raw()
{
    long r;

    if (++inext_ >= 56) inext_ = 1;
    if (++inextp_ >= 56) inextp_ = 1;
    r = seed_array_[inext_] - seed_array_[inextp_];
    if (r == MBIG) r--;
    if (r < 0) r += MBIG;
    seed_array_[inext_] = r;
    return r;
}

/* (int)(r / MBIG * 4) sans virgule flottante : seuils k * MBIG / 4 arrondis au-dessus */
u8 NetRandom::next4()
{
    long r = next_raw();
    return (u8)((r >= 536870912L) + (r >= 1073741824L) + (r >= 1610612736L));
}

/* Valeur entiere dans [lo, hi[ : lo + (int)(Sample() * (hi - lo)), avec Sample() = raw / 2147483647.
   Calcul entier exact de floor(raw * range / 2147483647), sans flottant ni 64 bits (range < 2^8). */
long NetRandom::next_range(long lo, long hi_excl)
{
    long range = hi_excl - lo;
    long raw = next_raw();
    long xh = ((raw >> 16) * range) + (((raw & 0xFFFFL) * range) >> 16);   /* (raw * range) >> 16 */
    long xl = ((raw & 0xFFFFL) * range) & 0xFFFFL;                         /* bits 0..15 de raw * range */
    long q = xh >> 15;
    long r = ((xh & 0x7FFFL) << 16) | xl;                                  /* raw * range - q * 2^31 */
    if (r >= 2147483648UL - (unsigned long)(q + 1)) q++;                   /* diviseur 2^31 - 1 et non 2^31 */
    return lo + q;
}
