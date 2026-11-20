/* GHOST.CPP */
#include "ghost.h"
#include "world.h"
#include "levels.h"

/* Reperes de la maison (pixels labyrinthe, centre) */
#define HOUSE_EXIT_X     112
#define HOUSE_EXIT_Y     92          /* centre de la ligne 11, juste au-dessus de la porte */
#define HOUSE_INSIDE_Y   116
#define HOUSE_ENTRY_ROW  11          /* les yeux y entrent par les colonnes 13/14 */

Ghost::Ghost(u8 id_, int scatter_tx, int scatter_ty,
             int start_x, int start_y, u8 start_dir, u8 start_phase, s8 start_bob)
{
    id = id_;
    scatter_tx_ = scatter_tx;
    scatter_ty_ = scatter_ty;
    start_x_ = start_x;
    start_y_ = start_y;
    start_dir_ = start_dir;
    start_phase_ = start_phase;
    start_bob_ = start_bob;
    reset();
}

/* Replace le fantome a sa position de depart (debut de niveau ou apres une mort), en mode Scatter. */
void Ghost::reset()
{
    x = start_x_ * 256L;
    y = start_y_ * 256L;
    dir = start_dir_;
    phase = start_phase_;
    bob = start_bob_;
    mode = GM_SCATTER;
    frightened = 0;
    reverse = 0;
    acc = 0;
    anim = 0;
    target_tx = target_ty = 0;
}

/* Autorise un fantome de la maison a en sortir. */
void Ghost::release()
{
    if (phase == GP_HOUSE) phase = GP_EXITING;
}

/* actif : demi-tour a la prochaine tuile ; dans la maison ou en sortie : la demande est
   gardee et le fantome sortira vers la droite au lieu de la gauche */
void Ghost::request_reverse()
{
    if (phase != GP_EATEN) reverse = 1;
}

/* Changement de vague Scatter/Chase : un fantome actif prend le nouveau mode, tous demandent un demi-tour. */
void Ghost::on_wave_change(u8 new_mode)
{
    if (phase == GP_ACTIVE) mode = new_mode;
    request_reverse();
}

/* Tuile visee : l'entree de la maison pour les yeux, son coin en Scatter, sinon la cible de poursuite. */
void Ghost::current_target(const World& w, int* tx, int* ty) const
{
    if (phase == GP_EATEN) { *tx = 13; *ty = HOUSE_ENTRY_ROW; return; }
    if (mode == GM_SCATTER && !ignores_scatter()) {
        *tx = scatter_tx_; *ty = scatter_ty_;
        return;
    }
    chase_target(w, tx, ty);
}

/* choix de la direction a un centre de tuile : haut, gauche, bas, droite ;
   pas de demi-tour ; egalite : le premier teste gagne */
u8 Ghost::choose_direction(const World& w, int tx, int ty)
{
    static const u8 order[4] = { DIR_UP, DIR_LEFT, DIR_DOWN, DIR_RIGHT };
    int ttx, tty, i, nx, ny, dx, dy;
    long dist, best = 0x7FFFFFFFL;
    u8 d, t, best_dir = dir;
    bool8 up_forbidden;

    current_target(w, &ttx, &tty);
    target_tx = (s16)ttx;
    target_ty = (s16)tty;
    up_forbidden = (phase == GP_ACTIVE && (maze_terrain(tx, ty) & T_NOUP)) ? YES : NO;

    for (i = 0; i < 4; i++) {
        d = order[i];
        if (d == dir_opposite(dir)) continue;
        if (d == DIR_UP && up_forbidden) continue;
        nx = tx + dir_dx(d);
        ny = ty + dir_dy(d);
        if (nx < 0 || nx >= MAZE_W || ny < 0 || ny >= MAZE_H) continue;
        t = maze_terrain(nx, ny);
        if (t & T_WALL) continue;
        if ((t & T_DOOR) && phase != GP_EATEN) continue;     /* la porte : seulement les yeux */
        dx = nx - ttx;
        dy = ny - tty;
        dist = (long)dx * dx + (long)dy * dy;
        if (dist < best) { best = dist; best_dir = d; }
    }
    return best_dir;
}

/* fantome effraye : le generateur choisit une direction de depart, puis on teste dans le
   sens horaire (haut, droite, bas, gauche) ; demi-tour interdit */
u8 Ghost::choose_frightened_direction(World& w, int tx, int ty)
{
    static const u8 clockwise[4] = { DIR_UP, DIR_RIGHT, DIR_DOWN, DIR_LEFT };
    u8 start = w.rng.next4();
    u8 i, d;
    int nx, ny;

    for (i = 0; i < 4; i++) {
        d = clockwise[(start + i) & 3];
        if (d == dir_opposite(dir)) continue;
        nx = tx + dir_dx(d);
        ny = ty + dir_dy(d);
        if (nx < 0 || nx >= MAZE_W || ny < 0 || ny >= MAZE_H) {
            if (ny == 14 && dir_is_horizontal(d)) return d;      /* hors grille : seul le tunnel est valide */
            continue;
        }
        if (!(maze_terrain(nx, ny) & (T_WALL | T_DOOR))) return d;
    }
    return dir;                                                   /* securite : fantome coince */
}

/* Vitesse du moment en 1/4096 px par tick : maison 50 %, sortie 40 %, yeux 160 %, sinon normale ou effraye,
   et la vitesse du tunnel l'emporte dans la zone lente. */
u16 Ghost::speed(u8 level) const
{
    const LevelDef* ld = level_def(level);
    u8 pct;

    if (phase == GP_HOUSE)   return speed_fp_x100((u16)ld->ghost_speed * 50U);   /* 50 % */
    if (phase == GP_EXITING) return speed_fp_x100((u16)ld->ghost_speed * 40U);   /* 40 % */
    if (phase == GP_EATEN)   return speed_fp(160);                               /* yeux : 160 % */

    pct = base_speed_percent(ld);
    if (frightened) pct = ld->ghost_fright_speed;
    if (tile_y() == 14 && (tile_x() <= 5 || tile_x() >= 22)) pct = ld->tunnel_speed;   /* le tunnel l'emporte */
    return speed_fp(pct);
}

/* va-et-vient de +-4 pixels autour du centre de la maison */
void Ghost::move_in_house()
{
    y += (long)bob * 256L;
    if (py() >= HOUSE_INSIDE_Y + 4)      { y = (HOUSE_INSIDE_Y + 4) * 256L; bob = -1; dir = DIR_UP; }
    else if (py() <= HOUSE_INSIDE_Y - 4) { y = (HOUSE_INSIDE_Y - 4) * 256L; bob = 1;  dir = DIR_DOWN; }
}

/* sortie : d'abord en x vers 112, puis vers le haut jusqu'au-dessus de la porte */
void Ghost::move_exiting(const World& w)
{
    if (px() != HOUSE_EXIT_X) {
        if (px() < HOUSE_EXIT_X) { x += 256L; dir = DIR_RIGHT; }
        else                     { x -= 256L; dir = DIR_LEFT; }
    } else if (py() > HOUSE_EXIT_Y) {
        y -= 256L;
        dir = DIR_UP;
    } else {                                    /* seuil franchi : actif, mode de la vague courante */
        phase = GP_ACTIVE;
        mode = w.waves.mode();
        dir = reverse ? DIR_RIGHT : DIR_LEFT;   /* demi-tour memorise : sortie vers la droite */
        reverse = 0;
    }
}

/* Avance d'un pixel dans le labyrinthe ; au centre d'une tuile, applique le demi-tour demande ou choisit
   la prochaine direction (aleatoire si effraye). */
void Ghost::move_in_maze(World& w)
{
    if (centered()) {                           /* centre de tuile : decision */
        if (reverse && phase == GP_ACTIVE) {
            dir = dir_opposite(dir);
            reverse = 0;
        } else {
            reverse = 0;
            if (phase == GP_ACTIVE && frightened) dir = choose_frightened_direction(w, tile_x(), tile_y());
            else                                  dir = choose_direction(w, tile_x(), tile_y());
        }
    }
    move_one_pixel();
    wrap_tunnel();
}

/* Un tick du fantome : renaissance des yeux arrives a la maison, puis autant de pixels que la vitesse l'impose. */
void Ghost::update(World& w, u8 level)
{
    u8 n, i;

    if (phase == GP_EATEN && tile_y() == HOUSE_ENTRY_ROW && (tile_x() == 13 || tile_x() == 14)) {
        phase = GP_EXITING;                     /* yeux arrives : renait dans la maison */
        x = HOUSE_EXIT_X * 256L;
        y = HOUSE_INSIDE_Y * 256L;
        return;
    }

    n = pixels_to_move(speed(level));
    for (i = 0; i < n; i++) {
        if (phase == GP_HOUSE)        move_in_house();
        else if (phase == GP_EXITING) move_exiting(w);
        else                          move_in_maze(w);
    }
    anim++;
}

/* ================================================================== BLINKY */

Blinky::Blinky() : Ghost(GHOST_BLINKY, 25, -3, 112, HOUSE_EXIT_Y, DIR_LEFT, GP_ACTIVE, -1)
{
    elroy = 0;
    suspended_ = NO;
}

/* Remet Cruise Elroy a zero ; apres une mort, il reste suspendu tant que Clyde n'est pas sorti. */
void Blinky::reset_elroy(bool8 suspended_after_death)
{
    elroy = 0;
    suspended_ = suspended_after_death;
}

/* Met a jour le niveau de Cruise Elroy (0, 1 ou 2) selon le nombre de gommes restantes. */
void Blinky::update_elroy(u16 dots_left, u8 level, const Ghost& clyde)
{
    const LevelDef* ld = level_def(level);

    if (suspended_ && clyde.phase != GP_HOUSE && clyde.phase != GP_EXITING)
        suspended_ = NO;
    if (suspended_)                      elroy = 0;
    else if (dots_left <= ld->elroy2_dots) elroy = 2;
    else if (dots_left <= ld->elroy1_dots) elroy = 1;
    else                                 elroy = 0;
}

/* Vitesse de base de Blinky : accelere avec Cruise Elroy. */
u8 Blinky::base_speed_percent(const LevelDef* ld) const
{
    if (elroy == 2) return ld->elroy2_speed;
    if (elroy == 1) return ld->elroy1_speed;
    return ld->ghost_speed;
}

/* Blinky vise directement la tuile de Pac-Man. */
void Blinky::chase_target(const World& w, int* tx, int* ty) const
{
    *tx = w.pac.tile_x();
    *ty = w.pac.tile_y();
}

/* ================================================================== PINKY */

Pinky::Pinky() : Ghost(GHOST_PINKY, 2, -3, 112, HOUSE_INSIDE_Y, DIR_DOWN, GP_HOUSE, 1) {}

/* Pinky vise 4 tuiles devant Pac-Man (vers le haut : aussi 4 a gauche, bug de l'arcade). */
void Pinky::chase_target(const World& w, int* tx, int* ty) const
{
    *tx = w.pac.tile_x();
    *ty = w.pac.tile_y();
    switch (w.pac.dir) {
    case DIR_UP:    *ty -= 4; *tx -= 4; break;      /* bug de l'arcade : 4 en haut ET 4 a gauche */
    case DIR_DOWN:  *ty += 4; break;
    case DIR_LEFT:  *tx -= 4; break;
    default:        *tx += 4; break;
    }
}

/* ================================================================== INKY */

Inky::Inky() : Ghost(GHOST_INKY, 27, 31, 96, HOUSE_INSIDE_Y, DIR_UP, GP_HOUSE, -1) {}

/* Inky vise le symetrique de Blinky par rapport a un point situe 2 tuiles devant Pac-Man. */
void Inky::chase_target(const World& w, int* tx, int* ty) const
{
    int px = w.pac.tile_x(), py = w.pac.tile_y();
    int bx = w.blinky.tile_x(), by = w.blinky.tile_y();

    switch (w.pac.dir) {                            /* pivot : 2 tuiles devant Pac-Man (meme bug en haut) */
    case DIR_UP:    py -= 2; px -= 2; break;
    case DIR_DOWN:  py += 2; break;
    case DIR_LEFT:  px -= 2; break;
    default:        px += 2; break;
    }
    *tx = bx + (px - bx) * 2;                       /* vecteur Blinky -> pivot, double */
    *ty = by + (py - by) * 2;
}

/* ================================================================== CLYDE */

Clyde::Clyde() : Ghost(GHOST_CLYDE, 0, 31, 128, HOUSE_INSIDE_Y, DIR_UP, GP_HOUSE, -1) {}

/* Clyde poursuit Pac-Man de loin et retourne a son coin quand il en est a moins de 8 tuiles. */
void Clyde::chase_target(const World& w, int* tx, int* ty) const
{
    int dx = tile_x() - w.pac.tile_x();
    int dy = tile_y() - w.pac.tile_y();

    if (dx * dx + dy * dy >= 64) {                  /* a 8 tuiles ou plus : poursuit Pac-Man */
        *tx = w.pac.tile_x();
        *ty = w.pac.tile_y();
    } else {                                        /* plus pres : retourne a son coin */
        *tx = scatter_tx_;
        *ty = scatter_ty_;
    }
}
