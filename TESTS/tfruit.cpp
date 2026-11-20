#include <stdio.h>
#include "world.h"
#include "levels.h"
long tick_hz_x100 = 6000; int fails=0;
#define CHECK(c,m) do{ if(c) printf("ok   : %s\n",m); else {printf("FAIL: %s\n",m); fails++;} }while(0)
int main(){
    maze_load(); MazeState m; maze_state_reset(&m);
    CHECK(m.dots_total==244,"244 gommes");
    Fruit f; f.seed(7);
    /* seuils */
    CHECK(f.update(1,69,0,0)==0 && !f.active,"69 gommes : pas de fruit");
    f.update(1,70,0,0); CHECK(f.active && f.value==100 && (f.flags&1) && !(f.flags&2),"70 gommes : cerise 100");
    CHECK(f.timer>=540 && f.timer<=600,"duree 9 a 10 s (60 Hz)");
    /* disparition */
    Fruit g; g.seed(3); g.update(2,70,0,0); int n=0; while(g.active&&n<2000){ g.update(2,70,0,0); n++; }
    CHECK(!g.active && n>=538 && n<=600,"disparait apres 9-10 s");
    CHECK(g.value==300,"niveau 2 : fraise 300");
    /* manger : pac sur la tuile */
    Fruit h; h.seed(5); h.update(5,70,0,0); h.update(5,70,0,0);
    u16 p=h.update(5,70,13,17);
    CHECK(p==700 && !h.active && h.score_visible && h.score_timer==119,"mange : 700 (niv.5), score 119 ticks restants");
    n=0; while(h.score_visible&&n<500){ h.update(5,70,0,0); n++; }
    CHECK(n==119,"score affiche 2 s");
    /* pas deux fois le meme seuil */
    CHECK(h.update(5,100,0,0)==0 && !h.active,"pas de re-apparition au meme seuil");
    h.update(5,170,0,0); CHECK(h.active && (h.flags&2),"170 gommes : 2e fruit");
    /* mort : fruit cache, seuils conserves */
    World w; w.reset(1,0,0); w.fruit.flags=1; w.fruit.active=YES; w.reset(1,1,0);
    CHECK(!w.fruit.active && w.fruit.flags==1,"apres mort : fruit cache, seuils gardes");
    /* niveaux : valeurs .NET */
    u16 exp[]={100,300,500,500,700,700,1000,1000,2000,2000,3000,3000,5000,5000,5000,5000,5000,5000,5000,5000,5000,5000,5000};
    bool ok=true; for(int l=1;l<=23;l++) if(level_def(l)->fruit_points!=exp[l-1]) ok=false;
    CHECK(ok,"valeurs par niveau = .NET");
    /* World : EV_FRUIT apres 70 gommes puis passage sur la tuile */
    World x; x.reset(1,0,0); for(int g2=0;g2<4;g2++) x.ghost[g2]->x=(long)(2*8+4)*256, x.ghost[g2]->y=(long)(1*8+4)*256;
    MazeState mm; maze_state_reset(&mm); mm.dots_left=mm.dots_total-70;
    x.pac.x=(long)(13*8+4)*256; x.pac.y=(long)(17*8+4)*256; x.pac.stall=2;
    u8 ev=0; x.update(&mm,DIR_NONE,1); x.pac.stall=2;
    ev=x.update(&mm,DIR_NONE,1);
    CHECK(x.fruit.active||(ev&EV_FRUIT),"World : le fruit apparait a 70");
    if(!(ev&EV_FRUIT)){ x.pac.stall=2; ev=x.update(&mm,DIR_NONE,1);} 
    CHECK((ev&EV_FRUIT)&&x.fruit_points==100,"World : EV_FRUIT, 100 points");
    printf(fails?"ECHEC %d\n":"TOUT OK\n",fails); return fails;
}
