#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "pmtypes.h"
#include "scenes.h"
#include "render.h"
#include "sound.h"
#include "input.h"
#include "attract.h"
#include "intermis.h"
#include "timer.h"
#include "dirty.h"
#include "game.h"
#include "maze.h"
#include "levels.h"
#include "input.h"
static u32 now=0; static int cur_is_splash=1;
long tick_hz_x100=5600;
u32 timer_clocks(void){return now;}
void dirty_reset(void){}
void attract_enter(void){}
bool8 attract_update(void){return NO;}
void attract_draw(u16){}
void intermission_start(u8,u8){}
void render_draw_inter(u16,int,int,int,int,int,int){}
int intermission_update(void){return 0;}
void intermission_draw(u16){}
static unsigned long upd_n=0; static int want2=1;
bool8 key_pressed_edge(u8 k){ if(k==SC_I && want2 && cur_is_splash && upd_n>30){want2=0;return YES;} return NO;}
u8 input_dir(void){return 0;}
void render_build_maze_cache(const MazeState*){}
void render_blink_power(u16,int,int){}
void render_erase_tile(int,int){}
void render_begin(u16){}
void render_panel(u16){}
void render_panel_clip(u16,int,int,int,int){}
void render_text(u16,int,int,const char*,u8){}
void render_text_cached(u16,int,int,const char*,u8){}
void render_draw_sprite(u16,const Sprite*,int,int){}
void render_pac_sprite(u8,u8,Sprite*){}
bool8 render_pac_death_sprite(u8,Sprite*){return YES;}
void render_draw_ghost(u16,u8,u8,u8,u8,int,int){}
void render_draw_ghost_points(u16,u8,int,int){}
void render_marker(u16,int,int,u8){}
void render_lives(u16,int){}
void render_level_indicator(u16,u8){}
void render_draw_fruit(u16,u8,int,int){}
void render_draw_fruit_points(u16,u16,int,int){}
void render_maze_flash(bool8){}
void render_panel_attract(u16){}
void render_title_screen(u16){}
void sound_play(u8){}
void sound_set_loop(u8){}
void sound_stop_all(void){}
bool8 sound_busy(void){return NO;}
int main(int argc,char**argv){
    long hz=5600; tick_hz_x100=hz;
    maze_load();
    int cur=SC_SPLASH; const Scene* sc=scene_get(cur); sc->enter();
    long period,debt=0,dt; int n,i,next; u32 last=now; long vs=(long)(119318200UL/hz);
    unsigned long frames=0; int trans=0;
    printf("scene %d\n",cur);
    for(;;){
        period=(long)(119318200UL/(unsigned long)tick_hz_x100);
        now+=vs; dt=(long)(now-last); last+=(u32)dt; debt+=dt;
        n=(int)((debt+period/2)/period); if(n<1)n=1; if(n>4)n=4;
        debt-=(long)n*period; if(debt>period)debt=period; if(debt<-period)debt=-period;
        next=SC_STAY;
        for(i=0;i<n&&next==SC_STAY;i++){ upd_n++; next=sc->update(); }
        sc->draw((frames&1)?24576u:0u); frames++;
        if(next!=SC_STAY){
            sc->leave();
            printf("[inter id %d niveau %d] -> scene %d  (cur joueur %d, vies P1=%d P2=%d, jouant %d/%d, scores %lu/%lu) apres %lu frames\n",(int)scene_intermission_id,(int)scene_intermission_level,next,game.cur+1,game.p[0].lives,game.p[1].lives,game.p[0].playing,game.p[1].playing,game.p[0].score,game.p[1].score,frames);
            if(next==SC_QUIT||next==SC_TITLE&&trans>0) {printf("fin\n");return 0;}
            cur=next; cur_is_splash=(cur==SC_SPLASH); sc=scene_get(cur); sc->enter(); trans++;
            if(trans>40){printf("trop\n");return 1;}
        }
        if(frames>400000){printf("pas de fin\n");return 1;}
    }
}
