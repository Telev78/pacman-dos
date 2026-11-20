/* GHOSTHSE.CPP */
#include "ghosthse.h"
#include "levels.h"

/* Remet la maison a zero : limites des compteurs individuels du niveau ; apres une mort, les compteurs
   sauvegardes sont conserves et le compteur global (7 / 17 / 32 gommes) prend le relais. */
void GhostHouse::reset(u8 level, bool8 after_death, const u8* saved)
{
    u8 i;

    /* limites : niveau 1 : 0/30/60 ; niveau 2 : 0/0/50 ; ensuite 0/0/0 */
    limit_[0] = 0;
    limit_[1] = (u8)(level == 1 ? 30 : 0);
    limit_[2] = (u8)(level == 1 ? 60 : (level == 2 ? 50 : 0));
    for (i = 0; i < 3; i++) counter_[i] = (after_death && saved) ? saved[i] : 0;
    use_global_ = after_death;
    global_count_ = 0;
    idle_ticks_ = 0;
}

/* Prochain fantome a sortir (ordre Pinky, Inky, Clyde), ou 0 si la maison est vide. */
Ghost* GhostHouse::preferred() const
{
    u8 i;
    for (i = GHOST_PINKY; i <= GHOST_CLYDE; i++)
        if (ghosts_[i]->phase == GP_HOUSE) return ghosts_[i];
    return 0;
}

/* sort si son compteur a atteint sa limite ; une seule sortie a la fois */
void GhostHouse::release_by_counter()
{
    Ghost* g;
    u8 i;

    if (use_global_) return;
    for (i = 0; i < GHOST_COUNT; i++)
        if (ghosts_[i]->phase == GP_EXITING) return;
    g = preferred();
    if (g && counter_[g->id - 1] >= limit_[g->id - 1])
        g->phase = GP_EXITING;
}

/* Un tick : sortie par compteur de gommes, puis sortie forcee si Pac-Man ne mange rien pendant trop longtemps. */
void GhostHouse::update(u8 level)
{
    Ghost* g;

    release_by_counter();
    g = preferred();
    if (!g) { idle_ticks_ = 0; return; }

    idle_ticks_++;
    /* regle d'inactivite : 4 s aux niveaux 1-4, 3 s ensuite */
    if (idle_ticks_ >= ticks_from_tenths((u16)(level < 5 ? 40 : 30))) {
        idle_ticks_ = 0;
        g->phase = GP_EXITING;                      /* sortie forcee */
    }
}

/* Une gomme a ete mangee : remet l'inactivite a zero et fait avancer le compteur global ou individuel. */
void GhostHouse::on_dot_eaten()
{
    Ghost* g;

    idle_ticks_ = 0;
    if (use_global_) {
        global_count_++;                            /* apres une mort : Pinky 7, Inky 17, Clyde 32 */
        if (global_count_ == 7)  ghosts_[GHOST_PINKY]->release();
        if (global_count_ == 17) ghosts_[GHOST_INKY]->release();
        if (global_count_ == 32 && ghosts_[GHOST_CLYDE]->phase == GP_HOUSE) {
            ghosts_[GHOST_CLYDE]->release();
            use_global_ = NO;                       /* retour aux compteurs individuels */
            global_count_ = 0;
        }
    } else {
        g = preferred();
        if (g && counter_[g->id - 1] < 255) counter_[g->id - 1]++;
    }
}
