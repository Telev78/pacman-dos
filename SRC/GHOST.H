/* GHOST.H - les 4 fantomes (regles de l'arcade)
 *
 * Ghost porte tout ce qui est commun (decision aux intersections, vitesse, maison,
 * sortie) ; chaque sous-classe ne definit que sa facon de viser Pac-Man en Chase.
 */
#ifndef PM_GHOST_H
#define PM_GHOST_H
#include "actor.h"
#include "waves.h"
#include "levels.h"

enum { GHOST_BLINKY, GHOST_PINKY, GHOST_INKY, GHOST_CLYDE, GHOST_COUNT };

/* Cycle de vie d'un fantome : dans la maison, en sortie, actif dans le labyrinthe,
   yeux seuls (retour a la maison) */
enum GhostPhase { GP_HOUSE, GP_EXITING, GP_ACTIVE, GP_EATEN };

class World;

class Ghost : public Actor {
public:
    u8  id;             /* GHOST_* */
    u8  phase;          /* GhostPhase */
    u8  mode;           /* GhostMode : significatif quand le fantome est actif */
    u8  frightened;     /* vulnerable (peut etre vrai dans la maison ou en sortie) */
    u8  reverse;        /* demi-tour demande : applique a la prochaine tuile (ou a la sortie) */
    s8  bob;            /* sens du va-et-vient dans la maison (+1 bas, -1 haut) */
    s16 target_tx, target_ty;   /* derniere tuile visee (affichage de debug) */

    Ghost(u8 id_, int scatter_tx, int scatter_ty,
          int start_x, int start_y, u8 start_dir, u8 start_phase, s8 start_bob);

    void reset();                               /* position et etat de depart */

    /* tuile visee en mode Chase (propre a chaque fantome) */
    virtual void chase_target(const World& w, int* tx, int* ty) const = 0;

    /* tuile reellement visee maintenant (Scatter, Chase ou retour des yeux) */
    void current_target(const World& w, int* tx, int* ty) const;

    void release();                             /* sort de la maison (s'il y est) */
    void request_reverse();                     /* demi-tour (sans effet pour les yeux) */
    void on_wave_change(u8 new_mode);           /* nouveau mode de vague + demi-tour */
    void update(World& w, u8 level);            /* un tick */

protected:
    int scatter_tx_, scatter_ty_;               /* coin vise en Scatter */

    /* Cruise Elroy : Blinky ignore le Scatter */
    virtual bool8 ignores_scatter() const { return NO; }
    /* vitesse de base en % (Blinky la change avec Elroy) */
    virtual u8 base_speed_percent(const LevelDef* ld) const { return ld->ghost_speed; }

private:
    int  start_x_, start_y_;
    u8   start_dir_, start_phase_;
    s8   start_bob_;

    u16  speed(u8 level) const;                 /* 1/4096 px par tick */
    /* choix de la prochaine direction vers la cible, au centre d'une tuile (hors demi-tour) */
    u8   choose_direction(const World& w, int tx, int ty);
    /* choix de la direction d'un fantome effraye : tirage au hasard parmi les directions possibles */
    u8   choose_frightened_direction(World& w, int tx, int ty);
    /* va-et-vient de haut en bas dans la maison */
    void move_in_house();
    /* sortie de la maison : recentrage en x, puis montee jusqu'a la porte */
    void move_exiting(const World& w);
    /* un pixel dans le labyrinthe, avec decision de direction au centre des tuiles */
    void move_in_maze(World& w);
};

/* ------------------------------------------------------------------ les 4 fantomes */

class Blinky : public Ghost {
public:
    u8 elroy;               /* 0, 1 ou 2 : niveau de Cruise Elroy */

    Blinky();
    /* remet Cruise Elroy a zero (suspendu apres une mort tant que Clyde n'est pas sorti) */
    void reset_elroy(bool8 suspended_after_death);
    /* a appeler chaque tick : seuils de gommes ; suspendu apres une mort tant que Clyde est dans la maison */
    void update_elroy(u16 dots_left, u8 level, const Ghost& clyde);

    virtual void chase_target(const World& w, int* tx, int* ty) const;     /* Pac-Man lui-meme */

protected:
    /* Cruise Elroy poursuit Pac-Man meme pendant les vagues Scatter */
    virtual bool8 ignores_scatter() const { return (bool8)(elroy > 0); }
    /* vitesse de base accrue par Cruise Elroy */
    virtual u8 base_speed_percent(const LevelDef* ld) const;

private:
    bool8 suspended_;
};

class Pinky : public Ghost {
public:
    Pinky();
    virtual void chase_target(const World& w, int* tx, int* ty) const;     /* 4 tuiles devant (bug : haut = haut + gauche) */
};

class Inky : public Ghost {
public:
    Inky();
    virtual void chase_target(const World& w, int* tx, int* ty) const;     /* symetrique de Blinky autour d'un pivot a 2 tuiles */
};

class Clyde : public Ghost {
public:
    Clyde();
    virtual void chase_target(const World& w, int* tx, int* ty) const;     /* loin : Pac-Man ; pres : son coin */
};

#endif
