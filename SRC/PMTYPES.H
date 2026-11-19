/* PMTYPES.H - types de base (Borland C++ 3.1 : pas de stdint.h, pas de bool) */
#ifndef PMTYPES_H
#define PMTYPES_H

typedef unsigned char  u8;
typedef unsigned int   u16;
typedef unsigned long  u32;
typedef signed char    s8;
typedef int            s16;
typedef long           s32;
typedef u8             bool8;

#define YES 1
#define NO  0

/* Directions (ordre arcade pour le depart : haut, gauche, bas, droite) */
enum { DIR_RIGHT = 0, DIR_LEFT = 1, DIR_UP = 2, DIR_DOWN = 3, DIR_NONE = 4 };

#endif
