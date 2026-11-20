#include <stdio.h>
#include "world.h"
#include "levels.h"
long tick_hz_x100 = 6000; int fails=0;
#define CHECK(c,m) do{ if(c) printf("ok   : %s\n",m); else {printf("FAIL: %s\n",m); fails++;} }while(0)
static void place_on(World&w,Ghost&g){ w.pac.x=(g.x>>11<<11)+4*256; w.pac.y=(g.y>>11<<11)+4*256; }
static u8 tick(World&w,MazeState&m,u8 lvl,u8 food=0){ w.pac.stall=2; w.test_food=food; return w.update(&m,DIR_NONE,lvl); }
int main(){
    maze_load(); MazeState m; maze_state_reset(&m);
    NetRandom r; r.seed(1);
    CHECK(r.next_raw()==534011718L && r.next_raw()==237820880L && r.next_raw()==1002897798L && r.next_raw()==1657007234L && r.next_raw()==1412011072L,"System.Random(1) : 5 premieres valeurs .NET");
    World w; w.reset(1,0,0); m.dots_left=200;
    for(int g=1;g<4;g++) w.ghost[g]->phase=GP_ACTIVE;
    w.pac.x=(long)(13*8+4)*256; w.pac.y=(long)(23*8+4)*256;
    u8 ev=tick(w,m,1,FOOD_POWER);
    CHECK((ev&EV_POWER)&&w.fright_ticks>=359&&w.fright_ticks<=360,"super gomme niv.1 : 6 s d'effroi (360 ticks a 60 Hz)");
    CHECK(w.ghost[0]->frightened&&w.ghost[1]->frightened&&w.ghost[2]->frightened&&w.ghost[3]->frightened,"les 4 fantomes sont effrayes");
    CHECK(w.ghost[0]->reverse&&w.ghost[3]->reverse,"demi-tour demande");
    /* fin du mode */
    World v=w; int n=0; while(v.fright_ticks && n<1000){ tick(v,m,1); n++; place_on(v,*v.ghost[0]); v.pac.x=(long)(2*8+4)*256; v.pac.y=(long)(1*8+4)*256; }
    CHECK(v.fright_ticks==0&&!v.ghost[0]->frightened,"fin du mode : fantomes normaux");
    /* manger 4 fantomes : 200 400 800 1600, gel 60 ticks */
    World e; e.reset(1,0,0); m.dots_left=200;
    for(int g=0;g<4;g++){ e.ghost[g]->phase=GP_ACTIVE; e.ghost[g]->frightened=1; }
    e.fright_ticks=300; u16 pts[4]={200,400,800,1600};
    for(int k=0;k<4;k++){
        Ghost&g=*e.ghost[k];
        /* place les autres loin de Pac-Man */
        for(int o=0;o<4;o++) if(o!=k){ e.ghost[o]->x=(long)(2*8+4)*256; e.ghost[o]->y=(long)(1*8+4)*256; }
        g.x=(long)(13*8+4)*256; g.y=(long)(23*8+4)*256; g.acc=0; place_on(e,g);
        e.pac.x=(long)(13*8+4)*256; e.pac.y=(long)(23*8+4)*256;
        u8 evk=tick(e,m,1);
        char msg[64]; sprintf(msg,"fantome %d mange : %u points",k,(unsigned)pts[k]);
        CHECK((evk&EV_GHOST_EATEN)&&e.eaten_points==pts[k]&&g.phase==GP_EATEN&&!g.frightened,msg);
        int fz=0; while(e.frozen()){ tick(e,m,1); fz++; if(fz>200)break; }
        CHECK(fz==60||k>=0&&fz==60,"gel de 60 ticks (1 s)");
    }
    /* mort : actif non effraye sur la tuile de Pac-Man */
    World d; d.reset(1,0,0); m.dots_left=200;
    d.ghost[0]->x=(long)(13*8+4)*256; d.ghost[0]->y=(long)(23*8+4)*256; d.ghost[0]->acc=0;
    for(int g=1;g<4;g++){ d.ghost[g]->x=(long)(2*8+4)*256; d.ghost[g]->y=(long)(1*8+4)*256; }
    d.pac.x=d.ghost[0]->x; d.pac.y=d.ghost[0]->y;
    CHECK(tick(d,m,1)&EV_DEATH,"collision avec un fantome actif : mort");
    d.reset(1,0,0); d.pac.x=(long)(13*8+4)*256; d.pac.y=(long)(14*8+4)*256+4*256-0; /* Pinky dans la maison, jamais dangereux */
    d.ghost[1]->x=d.pac.x; d.ghost[1]->y=d.pac.y; d.ghost[0]->x=(long)(2*8+4)*256; d.ghost[0]->y=(long)(1*8+4)*256;
    CHECK(!(tick(d,m,1)&EV_DEATH),"fantome dans la maison : pas de collision mortelle");
    d.reset(1,0,0); d.ghost[0]->phase=GP_EATEN; d.ghost[0]->x=(long)(13*8+4)*256; d.ghost[0]->y=(long)(23*8+4)*256; d.pac.x=d.ghost[0]->x; d.pac.y=d.ghost[0]->y;
    CHECK(!(tick(d,m,1)&EV_DEATH),"yeux : pas de collision mortelle");
    /* fin de niveau prioritaire */
    d.reset(1,0,0); m.dots_left=0; d.ghost[0]->x=(long)(13*8+4)*256; d.ghost[0]->y=(long)(23*8+4)*256; d.ghost[0]->acc=0; d.pac.x=d.ghost[0]->x; d.pac.y=d.ghost[0]->y;
    u8 ev2=tick(d,m,1,FOOD_DOT);
    CHECK((ev2&EV_LEVEL_CLEAR)&&!(ev2&EV_DEATH),"derniere gomme : victoire prioritaire sur la mort");
    /* niveau sans mode effraye (17) : pas d'effroi, demi-tour seulement */
    World z; z.reset(17,0,0); m.dots_left=200; z.ghost[0]->phase=GP_ACTIVE;
    z.pac.x=(long)(2*8+4)*256; z.pac.y=(long)(1*8+4)*256;
    tick(z,m,17,FOOD_POWER);
    CHECK(z.fright_ticks==0&&!z.ghost[0]->frightened&&z.ghost[0]->reverse,"niveau 17 : demi-tour sans effroi");
    /* vitesse Pac-Man effraye */
    CHECK(level_def(1)->pac_fright_speed==90&&level_def(1)->ghost_fright_speed==50,"niveau 1 : Pac-Man 90 %, fantomes 50 % en effroi");
    printf(fails?"ECHECS\n":"TOUT OK\n"); return fails;
}
