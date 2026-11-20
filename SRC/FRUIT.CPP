/* FRUIT.CPP */
#include "fruit.h"
#include "levels.h"

/* Fruit inactif et cache. */
Fruit::Fruit()
{
    flags = 0;
    hide();
    value = 100;
    timer = score_timer = 0;
    rng.seed(1);
}

/* Fait apparaitre le fruit du niveau pour 9 a 10 secondes (duree tiree au hasard). */
void Fruit::spawn(u8 level)
{
    active = YES;
    timer = ticks_from_frames60((u16)(540 + rng.next_range(0, 61)));     /* 9 a 10 s */
    value = level_def(level)->fruit_points;
}

/* Un tick : declenche l'apparition aux seuils de gommes (70 et 170), gere le temps restant et le score
   affiche apres capture. Retourne les points gagnes (0 si Pac-Man n'a rien mange). */
u16 Fruit::update(u8 level, u16 dots_eaten, int pac_tx, int pac_ty)
{
    u16 points = 0;

    if (active) {
        if (timer) timer--;
        if (timer == 0) {
            active = NO;                                    /* disparait apres 9 a 10 s */
        } else if (pac_tx == TILE_X && pac_ty == TILE_Y) {
            active = NO;
            score_visible = YES;
            score_timer = ticks_from_frames60(120);         /* score affiche 2 s */
            points = value;
        }
    }
    if (score_visible) {
        if (score_timer) score_timer--;
        if (score_timer == 0) score_visible = NO;
    }
    if (!(flags & SPAWNED_70) && dots_eaten >= 70) {
        flags |= SPAWNED_70;
        spawn(level);
    }
    if (!(flags & SPAWNED_170) && dots_eaten >= 170) {
        flags |= SPAWNED_170;
        spawn(level);
    }
    return points;
}
