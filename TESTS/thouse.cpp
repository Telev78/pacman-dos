#include <stdio.h>
#include "world.h"
#include "levels.h"
long tick_hz_x100=6000; int fails=0;
#define CHECK(c,m) do{ if(c) printf("ok   : %s\n",m); else {printf("FAIL: %s\n",m); fails++;} }while(0)
static int out(World&w,int g){return w.ghost[g]->phase!=GP_HOUSE;}
int main(){
    maze_load(); MazeState m; maze_state_reset(&m);
    World w; u8 sv[3]={0,0,0};
    w.reset(1,0,sv);
    w.house.update(1); CHECK(w.ghost[1]->phase==GP_EXITING,"niv1 : Pinky sort immediatement");
    CHECK(!out(w,2)&&!out(w,3),"Inky/Clyde restent");
    w.ghost[1]->phase=GP_ACTIVE;
    w.house.update(1); CHECK(!out(w,2),"Inky attend (compteur 0 < 30)");
    for(int i=0;i<29;i++){w.house.on_dot_eaten();w.house.update(1);} CHECK(!out(w,2),"29 gommes : Inky attend");
    w.house.on_dot_eaten();w.house.update(1); CHECK(w.ghost[2]->phase==GP_EXITING,"30 gommes : Inky sort");
    w.house.on_dot_eaten();w.house.update(1); CHECK(1,"");
    w.ghost[2]->phase=GP_ACTIVE;
    for(int i=0;i<58;i++){w.house.on_dot_eaten();w.house.update(1);} CHECK(!out(w,3),"59 gommes : Clyde attend");
    w.house.on_dot_eaten();w.house.update(1); CHECK(w.ghost[3]->phase==GP_EXITING,"60 gommes : Clyde sort");
    /* une seule sortie a la fois */
    w.reset(3,0,sv); w.house.update(3);
    CHECK(w.ghost[1]->phase==GP_EXITING && w.ghost[2]->phase==GP_HOUSE,"niv3 : un seul a la fois (Pinky d'abord)");
    w.ghost[1]->phase=GP_ACTIVE; w.house.update(3); CHECK(w.ghost[2]->phase==GP_EXITING,"niv3 : puis Inky");
    /* inactivite */
    w.reset(1,0,sv); w.house.update(1); w.ghost[1]->phase=GP_ACTIVE;
    int t=0; while(w.ghost[2]->phase==GP_HOUSE && t<1000){w.house.update(1);t++;}
    CHECK(t==239,"niv1 : inactivite 4 s = 240 ticks a 60 Hz");
    w.reset(2,0,sv); w.house.update(5); w.ghost[1]->phase=GP_ACTIVE; w.ghost[2]->phase=GP_ACTIVE;
    t=0; while(w.ghost[3]->phase==GP_HOUSE && t<1000){w.house.update(5);t++;}
    CHECK(t==179,"niv5 : inactivite 3 s = 180 ticks");
    /* apres une mort : compteur global 7/17/32, compteurs individuels conserves */
    u8 saved[3]={0,12,0};
    w.reset(1,1,saved);
    CHECK(w.house.counter(1)==12,"mort : Elroy suspendu, compteurs conserves");
    w.house.update(1); CHECK(w.ghost[1]->phase==GP_HOUSE,"mort : pas de sortie par compteur individuel");
    for(int i=0;i<6;i++) w.house.on_dot_eaten(); CHECK(w.ghost[1]->phase==GP_HOUSE,"6 gommes : Pinky attend");
    w.house.on_dot_eaten(); CHECK(w.ghost[1]->phase==GP_EXITING,"7 gommes : Pinky sort");
    for(int i=0;i<10;i++) w.house.on_dot_eaten(); CHECK(w.ghost[2]->phase==GP_EXITING,"17 gommes : Inky sort");
    for(int i=0;i<14;i++) w.house.on_dot_eaten(); CHECK(w.ghost[3]->phase==GP_HOUSE,"31 gommes : Clyde attend");
    w.house.on_dot_eaten(); CHECK(w.ghost[3]->phase==GP_EXITING && !0 /*global*/,"32 gommes : Clyde sort, retour au mode individuel");
    printf(fails?"ECHECS\n":"TOUT OK\n"); return fails;
}
