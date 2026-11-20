/* FRUIT.H - fruit bonus : apparition (70 et 170 gommes mangees), duree, collision, score affiche.
   Regles du projet .NET (FruitManager.cs) ; la duree (9 a 10 s) est tiree au hasard, comme en .NET. */
#ifndef PM_FRUIT_H
#define PM_FRUIT_H
#include "pmtypes.h"
#include "netrand.h"

class Fruit {
public:
    enum { SPAWNED_70 = 1, SPAWNED_170 = 2 };
    enum { TILE_X = 13, TILE_Y = 17 };          /* tuile du fruit (sous la maison des fantomes) */
    enum { CENTER_X = 112, CENTER_Y = 140 };    /* centre du sprite, en pixels du labyrinthe */

    u8    flags;            /* seuils deja passes (conserves apres une mort, par joueur) */
    bool8 active;           /* le fruit est visible */
    bool8 score_visible;    /* le score du fruit mange est affiche */
    u16   value;            /* points du fruit (selon le niveau) */
    u16   timer;            /* ticks restants avant disparition */
    u16   score_timer;      /* ticks restants d'affichage du score */
    NetRandom rng;

    Fruit();
    void seed(long s) { rng.seed(s); }
    void new_level() { flags = 0; hide(); }
    void hide() { active = NO; score_visible = NO; }

    /* A appeler a chaque tick de jeu, AVANT le deplacement de Pac-Man (comme en .NET).
       dots_eaten : gommes mangees dans ce niveau. Retourne les points si Pac-Man mange le fruit, sinon 0. */
    u16 update(u8 level, u16 dots_eaten, int pac_tx, int pac_ty);

private:
    void spawn(u8 level);
};

#endif
