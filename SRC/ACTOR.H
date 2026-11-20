/* ACTOR.H - base commune de Pac-Man et des fantomes
 *
 * Repere : pixels du LABYRINTHE (origine = coin haut-gauche du labyrinthe, 224x248),
 * en 1/256 pixel. Ecran : x_ecran = x + MAZE_X, y_ecran = y + MAZE_Y.
 * Une tuile = 8x8 pixels, son centre est a (8*t + 4).
 * (L'arcade a 24 pixels de plus en haut : y_arcade = y + 24.)
 */
#ifndef PM_ACTOR_H
#define PM_ACTOR_H
#include "pmtypes.h"

/* directions : DIR_RIGHT 0, DIR_LEFT 1, DIR_UP 2, DIR_DOWN 3 (voir PMTYPES.H) */
inline int dir_dx(u8 d) { return d == DIR_RIGHT ? 1 : (d == DIR_LEFT ? -1 : 0); }
inline int dir_dy(u8 d) { return d == DIR_DOWN  ? 1 : (d == DIR_UP   ? -1 : 0); }
inline u8  dir_opposite(u8 d) { return (u8)(d ^ 1); }          /* 0<->1 et 2<->3 */
inline bool8 dir_is_horizontal(u8 d) { return (bool8)(d < DIR_UP); }

class Actor {
public:
    s32 x, y;           /* centre, 1/256 pixel */
    u8  dir;            /* direction courante */
    u16 acc;            /* fraction de pixel accumulee (1/4096) */
    u8  anim;           /* compteur d'animation */

    int  px() const        { return (int)(x >> 8); }
    int  py() const        { return (int)(y >> 8); }
    int  tile_x() const    { return px() >> 3; }
    int  tile_y() const    { return py() >> 3; }
    bool8 centered_x() const { return (bool8)((px() & 7) == 4); }
    bool8 centered_y() const { return (bool8)((py() & 7) == 4); }
    bool8 centered() const   { return (bool8)(centered_x() && centered_y()); }   /* centre de tuile */

    /* ajoute la vitesse (1/4096 px/tick) et retourne le nombre de pixels entiers a parcourir */
    u8 pixels_to_move(u16 speed)
    {
        u8 n;
        acc += speed;
        n = (u8)(acc >> 12);
        acc &= 0xFFF;
        return n;
    }

    /* avance d'un pixel dans la direction courante */
    void move_one_pixel() { x += dir_dx(dir) * 256L; y += dir_dy(dir) * 256L; }

    /* tunnel : sorti a gauche en x = -12 -> reapparait en 236 ;
       sorti a droite en x = 244 -> reapparait en -4 */
    void wrap_tunnel()
    {
        if (x <= -12L * 256L)       x = 236L * 256L;
        else if (x >= 244L * 256L)  x = -4L * 256L;
    }
};

#endif
