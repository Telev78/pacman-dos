/* GAME.H - etat de partie, prevu pour 1 ou 2 joueurs
 *
 * Chaque joueur a SON PROPRE etat (score, vies, niveau, gommes restantes,
 * fruits, compteurs de la maison des fantomes). Au changement de joueur
 * on reconstruit le cache du labyrinthe depuis MazeState du nouveau joueur.
 */
#ifndef GAME_H
#define GAME_H
#include "pmtypes.h"
#include "maze.h"

#define MAX_PLAYERS 2
#define EXTRA_LIFE_SCORE 10000UL

struct PlayerState {
    u32  score;
    u8   lives;
    u8   level;                 /* 1.. */
    bool8 extra_life_given;
    bool8 playing;              /* toujours en vie dans la partie */
    u8   ghost_dot_counter[3];  /* compteurs personnels (Pinky, Inky, Clyde), conserves apres une mort */
    u8   fruit_flags;           /* seuils de fruit deja passes (Fruit::flags) */
    bool8 lost_life;            /* a perdu une vie dans ce niveau : compteur global au prochain depart */
    MazeState maze;
};

struct GameState {
    u8   nplayers;              /* 1 ou 2 */
    u8   cur;                   /* joueur courant 0..1 */
    u32  hiscore;
    PlayerState p[MAX_PLAYERS];
};

extern GameState game;

void game_new(u8 nplayers);                 /* demarre une partie */
PlayerState* game_player(void);              /* joueur courant */
void game_new_level(PlayerState* p);        /* gommes et compteurs remis a zero */
void game_add_score(u32 points);             /* gere hiscore et vie bonus */
bool8 game_switch_player(void);              /* passe au joueur suivant encore en jeu ;
                                                retourne YES si le joueur a change */
bool8 game_over(void);                       /* plus aucun joueur en jeu */
void hiscore_load(void);
/* ecrit le high score dans HISCORE.DAT */
void hiscore_save(void);

#endif
