#include <stdio.h>
#include <stdlib.h>
#include "world.h"
#include "levels.h"
long tick_hz_x100 = 6000;
/* usage : trace niveau gommes script ticks [eatk [apres_mort [powk]]]
   script 0 : Pac-Man immobile en (13,23) ; 1 : va-et-vient ligne 29 ; 2 : Pac-Man se place sur la tuile d'un fantome (change toutes les 300 ticks)
   eatk = 0 : tous les fantomes lances, maison/Pac-Man/collisions ignores ; sinon tick complet avec gommes simulees */
int main(int argc,char**argv){
    int level=atoi(argv[1]), dots=atoi(argv[2]), script=atoi(argv[3]), ticks=atoi(argv[4]);
    int eatk=argc>5?atoi(argv[5]):0; int ad=argc>6?atoi(argv[6]):0; int powk=argc>7?atoi(argv[7]):0;
    maze_load(); MazeState m; maze_state_reset(&m); m.dots_left=dots;
    static u8 sv[3]={0,0,0};
    World w; w.reset(level,(bool8)ad,sv);
    bool full = eatk||powk;
    if(!full) for(int g=1;g<4;g++) w.ghost[g]->release();
    for(int t=0;t<ticks;t++){
        int px,py; u8 pd;
        if(script==0){ px=112; py=188; pd=DIR_LEFT; }
        else if(script==1){ px=8*(2+((t/60)%24))+4; py=29*8+4; pd=((t/60)%2)?DIR_LEFT:DIR_RIGHT; }
        else { Ghost*g=w.ghost[(t/300+1)%4]; px=g->tile_x()*8+4; py=g->tile_y()*8+4; pd=DIR_LEFT; }
        w.pac.x=(long)px*256; w.pac.y=(long)py*256; w.pac.dir=pd;
        u8 ev=0;
        if(full){
            w.pac.stall=2;
            if(w.frozen()) {}              /* comme le portage Python : pas de gomme pendant le gel */
            else if(powk && t%powk==powk-1) w.test_food=FOOD_POWER;
            else if(eatk && t%eatk==eatk-1) w.test_food=FOOD_DOT;
            ev=w.update(&m,DIR_NONE,level);
        } else w.update_ghosts(&m,level);
        for(int g=0;g<4;g++){
            Ghost&e=*w.ghost[g];
            int d=e.dir==DIR_RIGHT?4:e.dir==DIR_LEFT?2:e.dir==DIR_UP?1:3;
            char ph=e.phase==GP_HOUSE?'H':e.phase==GP_EXITING?'X':e.phase==GP_ACTIVE?'A':'E';
            printf("%d %d %ld %ld %d %c %d\n",t,g,(long)(e.x>>8),(long)(e.y>>8),d,ph,(int)e.frightened);
        }
        if(ev){
            printf("EV %d",t);
            if(ev&EV_POWER) printf(" P"); else if(ev&EV_DOT) printf(" D");
            if(ev&EV_GHOST_EATEN) printf(" G%u",(unsigned)w.eaten_points);
            if(ev&EV_DEATH) printf(" X");
            printf("\n");
            if(ev&EV_DEATH) break;
        }
    }
}
