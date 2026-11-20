/* GAME.CPP */
#include "texts.h"
#include "paths.h"
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "sound.h"

GameState game;

/* Remet a neuf le labyrinthe, les compteurs de la maison et le fruit d'un joueur (nouveau niveau). */
void game_new_level(PlayerState* p)
{
    maze_state_reset(&p->maze);
    memset(p->ghost_dot_counter, 0, sizeof(p->ghost_dot_counter));
    p->lost_life = NO;
    p->fruit_flags = 0;
}

/* Nouvelle partie de 1 ou 2 joueurs : 3 vies, niveau 1, high score conserve. */
void game_new(u8 nplayers)
{
    u8 i;
    u32 hi = game.hiscore;
    memset(&game, 0, sizeof(game));
    game.hiscore = hi;
    game.nplayers = nplayers;
    game.cur = 0;
    for (i = 0; i < MAX_PLAYERS; i++) {
        game.p[i].lives = 3;
        game.p[i].level = 1;
        game.p[i].playing = (i < nplayers) ? YES : NO;
        game_new_level(&game.p[i]);
    }
}

/* Etat du joueur dont c'est le tour. */
PlayerState* game_player(void)
{
    return &game.p[game.cur];
}

/* Ajoute des points au joueur courant : met a jour le high score et accorde la vie bonus a 10 000 points. */
void game_add_score(u32 points)
{
    PlayerState* p = game_player();
    p->score += points;
    if (p->score > game.hiscore) game.hiscore = p->score;
    if (!p->extra_life_given && p->score >= EXTRA_LIFE_SCORE) {
        p->extra_life_given = YES;
        p->lives++;
        sound_play(SFX_EXTRA_LIFE);
    }
}

/* Donne la main a l'autre joueur s'il a encore des vies. Retourne YES si le joueur a change. */
bool8 game_switch_player(void)
{
    u8 next = (u8)((game.cur + 1) % game.nplayers);
    if (next != game.cur && game.p[next].playing) {
        game.cur = next;
        return YES;
    }
    return NO;
}

/* YES quand plus aucun joueur n'a de vie. */
bool8 game_over(void)
{
    u8 i;
    for (i = 0; i < game.nplayers; i++)
        if (game.p[i].playing) return NO;
    return YES;
}

/* Lit le high score dans HISCORE.DAT (a cote de l'executable) ; sans fichier, il reste a 0. */
void hiscore_load(void)
{
    FILE* f = fopen(app_path(FILE_HISCORE), "rb");
    if (!f) return;
    fread(&game.hiscore, sizeof(u32), 1, f);
    fclose(f);
}

/* Ecrit le high score dans HISCORE.DAT. */
void hiscore_save(void)
{
    FILE* f = fopen(app_path(FILE_HISCORE), "wb");
    if (!f) return;
    fwrite(&game.hiscore, sizeof(u32), 1, f);
    fclose(f);
}
