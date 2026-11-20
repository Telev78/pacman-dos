/* PACMAN.H - Pac-Man : deplacement, virages, gommes (regles de l'arcade) */
#ifndef PM_PACMAN_H
#define PM_PACMAN_H
#include "actor.h"
#include "maze.h"

class Pacman : public Actor {
public:
    u8  want_dir;           /* direction demandee par le joueur (DIR_NONE si rien) */
    u8  stall;              /* ticks d'arret apres une gomme */
    s16 last_tx, last_ty;   /* derniere tuile (pour ne manger qu'une fois) */
    s16 eat_tx, eat_ty;     /* tuile de la derniere gomme mangee */

    void reset();

    /* Un tick. Retourne FOOD_DOT / FOOD_POWER si une gomme vient d'etre mangee
       (tuile dans eat_tx / eat_ty), sinon 0. */
    u8 update(MazeState* maze, u8 wanted_dir, u8 level, bool8 frightened);

    u8 frame() const;       /* image de la bouche : 0 fermee, 1 demi, 2 grande */

private:
    /* virage possible dans la direction d depuis la position courante ? */
    bool8 can_turn(u8 d) const;
    bool8 step();           /* un pixel ; NO si bloque contre un mur */
    /* mange la gomme de la tuile courante ; retourne le type mange (0 = rien) */
    u8    eat(MazeState* maze);
};

#endif
