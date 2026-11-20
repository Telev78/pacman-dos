#include <stdio.h>
#include "world.h"
#include "levels.h"
typedef unsigned short u16x;
#include "demodata.h"
long tick_hz_x100 = 6000;
int main(){
    maze_load(); MazeState m; maze_state_reset(&m);
    World w; w.reset(1,0,0); w.fruit.seed(1980);
    u8 cnt[3]={0,0,0};
    unsigned frame=0, n=0; u8 dir=DIR_NONE; int ready=240;
    unsigned tick=0; int death=-1;
    // READY (240 ticks, aucune mise a jour du monde) ; le compteur de frames de la demo tourne des le debut
    for(;;){
        while(n<DEMO_COUNT && demo_entries[n].frame<=frame) dir=demo_entries[n++].dir;
        frame++;
        if(ready>0){ ready--; continue; }
        u8 ev=w.update(&m,dir,1); tick++;
        if(ev&EV_DOT||ev&EV_POWER){}
        if(ev&EV_FRUIT) printf("fruit mange frame %u (+%u)\n",frame,w.fruit_points);
        if(ev&EV_GHOST_EATEN) printf("fantome mange frame %u (+%u)\n",frame,w.eaten_points);
        if(ev&EV_DEATH){ death=frame; break; }
        if(ev&EV_LEVEL_CLEAR){ printf("niveau termine frame %u\n",frame); break; }
        if(frame>6000) break;
        if(frame%300==0) printf("frame %u pac (%d,%d) dots_left %u fright %u\n",frame,w.pac.px(),w.pac.py(),m.dots_left,w.fright_ticks);
    }
    printf("mort a la frame %d, derniere entree demo a la frame %u, gommes restantes %u\n",death,demo_entries[DEMO_COUNT-1].frame,m.dots_left);
}
