/* PACMAN.CPP */
#include "pacman.h"
#include "levels.h"

/* YES si Pac-Man peut entrer dans la tuile (ni mur ni porte de la maison). */
static bool8 can_enter(int tx, int ty)
{
    return (maze_terrain(tx, ty) & (T_WALL | T_DOOR)) ? NO : YES;
}

/* Replace Pac-Man a sa position de depart, tourne vers la gauche. */
void Pacman::reset()
{
    x = 112L * 256L;
    y = (23L * 8 + 4) * 256L;
    dir = DIR_LEFT;
    acc = 0;
    anim = 0;
    want_dir = DIR_NONE;
    stall = 0;
    last_tx = 14;
    last_ty = 23;
    eat_tx = eat_ty = 0;
}

/* Virage a angle droit possible ?
   1. l'axe perpendiculaire doit etre centre sur le couloir (sinon pas de nouveau virage) ;
   2. l'intersection testee est la tuile du centre de Pac-Man : toute la tuile compte,
      soit 4 pixels avant le centre et 3 apres ;
   3. cette tuile doit avoir une ouverture dans la direction demandee. */
bool8 Pacman::can_turn(u8 d) const
{
    if (d == dir) return NO;
    if (d == dir_opposite(dir)) return YES;             /* demi-tour : partout dans un couloir */
    if (dir_is_horizontal(dir)) {
        if (!centered_y()) return NO;
    } else {
        if (!centered_x()) return NO;
    }
    if (tile_x() < 0 || tile_x() >= MAZE_W) return NO;  /* pas de virage dans le tunnel */
    return can_enter(tile_x() + dir_dx(d), tile_y() + dir_dy(d));
}

/* Avance d'un pixel. Retourne NO si bloque contre un mur. */
bool8 Pacman::step()
{
    int off;

    if (want_dir != DIR_NONE && want_dir != dir && can_turn(want_dir))
        dir = want_dir;

    /* a l'arret contre un mur : seulement quand les DEUX axes sont centres */
    if (centered() && !can_enter(tile_x() + dir_dx(dir), tile_y() + dir_dy(dir)))
        return NO;

    move_one_pixel();

    /* ramene l'axe perpendiculaire vers l'axe du couloir (1 pixel par pas) :
       c'est ce qui "coupe" les virages */
    if (dir_is_horizontal(dir)) {
        off = py() & 7;
        if (off < 4) y += 256L; else if (off > 4) y -= 256L;
    } else {
        off = px() & 7;
        if (off < 4) x += 256L; else if (off > 4) x -= 256L;
    }
    wrap_tunnel();
    return YES;
}

/* Mange la gomme de la tuile courante (une seule fois par tuile). Retourne le type mange, et impose un arret
   de 1 tick (gomme) ou 3 ticks (super gomme). */
u8 Pacman::eat(MazeState* maze)
{
    int tx = tile_x(), ty = tile_y();
    u8 food;

    if (tx == last_tx && ty == last_ty) return 0;
    last_tx = (s16)tx;
    last_ty = (s16)ty;
    food = maze_eat(maze, tx, ty);
    if (food) {
        eat_tx = (s16)tx;
        eat_ty = (s16)ty;
        stall = (u8)(food == FOOD_POWER ? 3 : 1);       /* 1 / 3 images d'arret */
    }
    return food;
}

/* Un tick : purge l'arret, puis avance d'autant de pixels que la vitesse l'impose (virages compris) et mange
   la gomme de la tuile atteinte. Retourne le type de gomme mangee, 0 sinon. */
u8 Pacman::update(MazeState* maze, u8 wanted_dir, u8 level, bool8 frightened)
{
    u8 steps, i;
    bool8 moved = NO;

    want_dir = wanted_dir;
    if (stall) {
        stall--;
        return 0;
    }

    steps = pixels_to_move(speed_fp(frightened ? level_def(level)->pac_fright_speed
                                               : level_def(level)->pac_speed));
    for (i = 0; i < steps; i++) {                       /* tous les pixels du tick sont parcourus ... */
        if (!step()) break;
        moved = YES;
    }
    if (moved) anim++;
    return eat(maze);                                   /* ... puis la gomme de la tuile atteinte est mangee */
}

/* Image de la bouche (0 fermee, 1 mi-ouverte, 2 grande), qui avance avec la distance parcourue. */
u8 Pacman::frame() const
{
    static const u8 cycle[4] = { 0, 1, 2, 1 };
    return cycle[(anim >> 1) & 3];
}
