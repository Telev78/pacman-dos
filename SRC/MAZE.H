/* MAZE.H - labyrinthe : terrain fixe + etat des gommes (copie par joueur)
 *
 * Fichiers (texte, 31 lignes de 28 colonnes) :
 *   MAZE.TXT : terrain logique
 *       #  mur            -  porte de la maison    T  tunnel (couloir ralenti)
 *       .  gomme          o  super gomme
 *       ,  gomme sans virage haut (fantomes)       u  vide sans virage haut
 *       espace = couloir vide (les fins de ligne manquantes comptent comme des espaces)
 *   MAZE.MAP : indices de tuiles (2 chiffres hexa separes par des espaces),
 *       tuile 00 = vide, 01 = gomme, 02 = super gomme (voir CONFIG.H).
 *       Facultatif en mode debug (map_path = 0).
 */
#ifndef PM_MAZE_H
#define PM_MAZE_H
#include "pmtypes.h"

#define MAZE_W 28
#define MAZE_H 31

#define T_WALL   0x01
#define T_DOOR   0x02
#define T_TUNNEL 0x04
#define T_NOUP   0x08      /* les fantomes ne peuvent pas virer vers le haut ici */

#define FOOD_DOT   1
#define FOOD_POWER 2

struct MazeState {          /* propre a chaque joueur (2 joueurs) */
    u8  food[MAZE_H][MAZE_W];
    u16 dots_left;          /* gommes + super gommes restantes */
    u16 dots_total;
};

int   maze_load(void);                  /* labyrinthe integre dans le code (MAZEDATA.H) ; 0 = ok */
void  maze_state_reset(MazeState* m);          /* toutes les gommes presentes */
u8    maze_terrain(int tx, int ty);            /* T_* ; hors grille horizontale = tunnel */
bool8 maze_is_wall(int tx, int ty);
u8    maze_eat(MazeState* m, int tx, int ty);  /* retourne FOOD_* mange, ou 0 */
u8    maze_gfx_tile(const MazeState* m, int tx, int ty);  /* tuile a afficher */

#endif
