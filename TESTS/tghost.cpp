#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "world.h"
#include "levels.h"
long tick_hz_x100 = 6000;      /* 60 Hz : 1 tick = 1 image .NET, pour comparer aux valeurs de reference */
static int fails=0;
#define CHECK(c,msg) do{ if(!(c)){printf("FAIL: %s\n",msg);fails++;} else printf("ok   : %s\n",msg);}while(0)
static int T(s32 v){return (int)(v>>8)>>3;}

int main(){
    if(maze_load()){puts("load fail");return 1;}
    MazeState m; maze_state_reset(&m);
    World w;

    /* ---- 1. cibles (Chase) ---- */
    w.reset(1,0,0);
    w.pac.x=(long)(13*8+4)*256; w.pac.y=(long)(20*8+4)*256;       /* Pac-Man en (13,20) */
    for(int g=0;g<4;g++){ w.ghost[g]->phase=GP_ACTIVE; w.ghost[g]->mode=GM_CHASE; }
    int tx,ty;
    w.pac.dir=DIR_LEFT;  w.ghost[GHOST_BLINKY]->current_target(w,&tx,&ty); CHECK(tx==13&&ty==20,"Blinky vise Pac-Man");
    w.ghost[GHOST_PINKY]->current_target(w,&tx,&ty); CHECK(tx==9&&ty==20,"Pinky : 4 a gauche");
    w.pac.dir=DIR_RIGHT; w.ghost[GHOST_PINKY]->current_target(w,&tx,&ty); CHECK(tx==17&&ty==20,"Pinky : 4 a droite");
    w.pac.dir=DIR_DOWN;  w.ghost[GHOST_PINKY]->current_target(w,&tx,&ty); CHECK(tx==13&&ty==24,"Pinky : 4 en bas");
    w.pac.dir=DIR_UP;    w.ghost[GHOST_PINKY]->current_target(w,&tx,&ty); CHECK(tx==9&&ty==16,"Pinky : bug du haut (4 haut + 4 gauche)");
    /* Inky : Blinky en (10,14) */
    w.ghost[GHOST_BLINKY]->x=(long)(10*8+4)*256; w.ghost[GHOST_BLINKY]->y=(long)(14*8+4)*256;
    w.pac.dir=DIR_RIGHT; w.ghost[GHOST_INKY]->current_target(w,&tx,&ty);   /* pivot (15,20) ; B + 2*(P-B) = (20,26) */
    CHECK(tx==20&&ty==26,"Inky : vecteur Blinky->pivot double (droite)");
    w.pac.dir=DIR_UP; w.ghost[GHOST_INKY]->current_target(w,&tx,&ty);      /* pivot (11,18) ; (12,22) */
    CHECK(tx==12&&ty==22,"Inky : bug du haut (2 haut + 2 gauche)");
    /* Clyde */
    w.ghost[GHOST_CLYDE]->x=(long)(13*8+4)*256; w.ghost[GHOST_CLYDE]->y=(long)(12*8+4)*256;   /* distance 8 */
    w.ghost[GHOST_CLYDE]->current_target(w,&tx,&ty); CHECK(tx==13&&ty==20,"Clyde a distance 8 : vise Pac-Man");
    w.ghost[GHOST_CLYDE]->y=(long)(13*8+4)*256;                                              /* distance 7 */
    w.ghost[GHOST_CLYDE]->current_target(w,&tx,&ty); CHECK(tx==0&&ty==31,"Clyde a distance 7 : son coin");
    /* Scatter */
    for(int g=0;g<4;g++) w.ghost[g]->mode=GM_SCATTER;
    w.ghost[0]->current_target(w,&tx,&ty); CHECK(tx==25&&ty==-3,"Scatter Blinky (25,-3)");
    w.ghost[1]->current_target(w,&tx,&ty); CHECK(tx==2&&ty==-3,"Scatter Pinky (2,-3)");
    w.ghost[2]->current_target(w,&tx,&ty); CHECK(tx==27&&ty==31,"Scatter Inky (27,31)");
    w.ghost[3]->current_target(w,&tx,&ty); CHECK(tx==0&&ty==31,"Scatter Clyde (0,31)");
    w.blinky.elroy=1; w.ghost[0]->current_target(w,&tx,&ty); CHECK(tx==13&&ty==20,"Elroy ignore le Scatter");
    w.ghost[0]->phase=GP_EATEN; w.ghost[0]->current_target(w,&tx,&ty); CHECK(tx==13&&ty==11,"Yeux : cible (13,11)");

    /* ---- 2. vagues niveau 1 (60 Hz) : changements a 7, 27, 34, 54, 59, 79, 84 s ---- */
    w.reset(1,0,0);
    int expect[7]={7,27,34,54,59,79,84}, k=0, okw=1;
    for(int t=1;t<=60*100;t++){
        u8 before=w.waves.mode(); m.dots_left=244;
        w.update_ghosts(&m,1);
        if(w.waves.mode()!=before){ if(k>=7||t!=expect[k]*60){ okw=0; printf("  vague a t=%d (attendu %d s)\n",t,k<7?expect[k]:-1);} k++; }
    }
    CHECK(okw&&k==7,"niveau 1 : 7 changements de mode aux bons instants");
    CHECK(w.waves.mode()==GM_CHASE && w.waves.index()==7,"niveau 1 : Chase final infini");
    /* niveaux 2+ : le Scatter 4 = 1 tick */
    w.reset(2,0,0); int t0=0,changes=0,chase_len=0;
    for(int t=1;t<=60*1100;t++){ u8 b=w.waves.mode(); m.dots_left=244; w.update_ghosts(&m,2); if(w.waves.mode()!=b){changes++; if(changes==6) t0=t; if(changes==7){chase_len=t-t0;} } }
    printf("  niveau 2 : %d changements ; Scatter 4 dure %d tick(s)\n",changes,chase_len);
    CHECK(changes==7&&chase_len==1,"niveau 2 : Scatter 4 = 1 tick");
    /* minuteur fige en Frightened */
    w.reset(1,0,0); w.fright_ticks=50000; for(int t=0;t<60*30;t++) w.update_ghosts(&m,1);
    CHECK(w.waves.index()==0&&w.waves.mode()==GM_SCATTER,"vagues figees pendant Frightened");

    /* ---- 3. maison : va-et-vient, sortie ---- */
    w.reset(1,0,0); m.dots_left=244;
    int miny=999,maxy=0;
    for(int t=0;t<400;t++){ w.update_ghosts(&m,1); int y=w.ghost[GHOST_PINKY]->y>>8; if(y<miny)miny=y; if(y>maxy)maxy=y; }
    CHECK(miny==112&&maxy==120&&w.ghost[GHOST_PINKY]->phase==GP_HOUSE,"Pinky : va-et-vient 112..120 dans la maison");
    w.ghost[GHOST_INKY]->release(); int tt=0; while(w.ghost[GHOST_INKY]->phase!=GP_ACTIVE && tt<2000){ w.update_ghosts(&m,1); tt++; }
    printf("  Inky sort en %d ticks, position (%ld,%ld) dir %d\n",tt,w.ghost[GHOST_INKY]->x>>8,w.ghost[GHOST_INKY]->y>>8,w.ghost[GHOST_INKY]->dir);
    CHECK(w.ghost[GHOST_INKY]->phase==GP_ACTIVE&&(w.ghost[GHOST_INKY]->x>>8)<=112&&(w.ghost[GHOST_INKY]->y>>8)<=92,"Inky actif a la sortie");
    CHECK(w.ghost[GHOST_INKY]->dir==DIR_LEFT||w.ghost[GHOST_INKY]->dir==DIR_RIGHT,"Inky sort en gauche");
    /* demi-tour memorise : sortie vers la droite */
    w.reset(1,0,0); w.ghost[GHOST_CLYDE]->release(); w.ghost[GHOST_CLYDE]->reverse=1;
    tt=0; while(w.ghost[GHOST_CLYDE]->phase!=GP_ACTIVE&&tt<2000){ w.update_ghosts(&m,1); tt++; }
    CHECK(w.ghost[GHOST_CLYDE]->dir==DIR_RIGHT||(w.ghost[GHOST_CLYDE]->x>>8)>112,"demi-tour en attente : sortie a droite");

    /* ---- 4. simulation longue, 4 fantomes lances, Pac-Man immobile puis mobile : invariants ---- */
    const char* names[4]={"Blinky","Pinky","Inky","Clyde"};
    for(int lvl=1; lvl<=5; lvl+=4){
        w.reset(lvl,0,0); m.dots_left=244;
        for(int g=1;g<4;g++) w.ghost[g]->release();
        long wall=0,rev_bad=0,notaligned_turn=0; int total=60*400;
        u8 prevdir[4]; for(int g=0;g<4;g++)prevdir[g]=w.ghost[g]->dir;
        int tunnel_wraps=0; long px_in_tunnel=0, ticks_in_tunnel=0, px_out=0, ticks_out=0;
        for(int t=0;t<total;t++){
            /* Pac-Man : promenade simple (aller-retour horizontal ligne 29) pour bouger la cible */
            w.pac.x=(long)(8*(2+((t/60)%24))+4)*256; w.pac.y=(long)(29*8+4)*256; w.pac.dir=(t/60)%2?DIR_LEFT:DIR_RIGHT;
            u8 mb=w.waves.mode(); static int lastchange=-1000; long ox[4],oy[4]; for(int g=0;g<4;g++){ox[g]=w.ghost[g]->x;oy[g]=w.ghost[g]->y;}
            w.update_ghosts(&m,lvl);
            if(w.waves.mode()!=mb) lastchange=t;
            for(int g=0;g<4;g++){
                Ghost&e=*w.ghost[g];
                int tx=T(e.x),ty=T(e.y);
                if(e.phase==GP_ACTIVE){
                    if(tx>=0&&tx<28&&maze_is_wall(tx,ty)) {wall++; if(wall<4)printf("  MUR %s t=%d tuile %d,%d\n",names[g],t,tx,ty);}
                    if(e.dir!=prevdir[g]){
                        bool isrev = (e.dir==(prevdir[g]^1)&&prevdir[g]<2)||(prevdir[g]>=2&&e.dir==(prevdir[g]==2?3:2));
                        if(isrev && t-lastchange>60 && !(g>0 && t<400)) rev_bad++;
                    }
                    int dx=(int)((e.x-ox[g])>>8), dy=(int)((e.y-oy[g])>>8);
                    int ad=abs(dx)+abs(dy);
                    if(ad>1 && abs(dx)<100) {}
                    if(ty==14&&(tx<=5||tx>=22)){ ticks_in_tunnel++; px_in_tunnel+=abs(dx);} else if(g==GHOST_PINKY) { ticks_out++; px_out+=abs(dx)+abs(dy);} 
                    if(abs(e.x-ox[g])>100L*256) tunnel_wraps++;
                }
                prevdir[g]=e.dir;
            }
        }
        printf("  niveau %d : murs=%ld demi-tours hors vague=%ld tunnel traverses=%d\n",lvl,wall,rev_bad,tunnel_wraps);
        printf("  vitesse tunnel %.3f px/tick vs hors tunnel (Pinky) %.3f\n",ticks_in_tunnel?(double)px_in_tunnel/ticks_in_tunnel:0.0,ticks_out?(double)px_out/ticks_out:0.0);
        CHECK(wall==0,"aucun fantome actif dans un mur");
        CHECK(rev_bad==0,"aucun demi-tour en dehors des changements de mode");
    }

    /* ---- 5. interdiction de monter aux intersections (12,11),(15,11),(12,23),(15,23) ---- */
    {
        w.reset(1,0,0); m.dots_left=244;
        Ghost&e=*w.ghost[GHOST_BLINKY]; e.phase=GP_ACTIVE; e.mode=GM_CHASE;
        w.pac.x=(long)(12*8+4)*256; w.pac.y=(long)(0*8+4)*256;          /* cible tout en haut */
        int violations=0;
        for(int cas=0;cas<2;cas++){
            int cx=cas?15:12, cy=23;
            e.x=(long)(cx*8+4-8)*256*(cas?-1:1)*0 + (long)((cas?cx+1:cx-1)*8+4)*256; e.y=(long)(cy*8+4)*256; e.dir=cas?DIR_LEFT:DIR_RIGHT; e.acc=0;
            /* arrive en (cx,cy) puis decision : jamais vers le haut */
            for(int t=0;t<20;t++){ int pty=e.y>>8; w.update_ghosts(&m,1); if(T(e.x)==cx&&T(e.y)==cy&&((e.x>>8)&7)==4&&e.dir==DIR_UP && ((e.y>>8)&7)==4) violations++; (void)pty; }
        }
        CHECK(violations==0,"pas de virage vers le haut sur les intersections interdites");
    }

    /* ---- 6. Elroy : seuils ---- */
    w.reset(1,0,0); m.dots_left=21; w.update_ghosts(&m,1); CHECK(w.blinky.elroy==0,"Elroy 0 a 21 gommes");
    m.dots_left=20; w.update_ghosts(&m,1); CHECK(w.blinky.elroy==1,"Elroy 1 a 20 gommes (niveau 1)");
    m.dots_left=10; w.update_ghosts(&m,1); CHECK(w.blinky.elroy==2,"Elroy 2 a 10 gommes (niveau 1)");
    w.blinky.reset_elroy(YES); w.update_ghosts(&m,1); CHECK(w.blinky.elroy==0,"Elroy suspendu");
    w.ghost[GHOST_CLYDE]->phase=GP_ACTIVE; w.update_ghosts(&m,1); CHECK(w.blinky.elroy==2,"Elroy repart quand Clyde est sorti");
    { double v[3]; long tot[3]={0,0,0};
      for(int e=0;e<3;e++){ w.reset(1,0,0); m.dots_left= e==0?244:(e==1?20:10);
        for(int win=0;win<40;win++){ w.ghost[0]->x=(long)(60)*256; w.ghost[0]->y=(long)(29*8+4)*256; w.ghost[0]->dir=DIR_RIGHT; w.ghost[0]->reverse=0; long x0=w.ghost[0]->x;
          for(int t=0;t<20;t++) w.update_ghosts(&m,1);
          tot[e]+=labs((w.ghost[0]->x-x0)>>8)+labs((w.ghost[0]->y-(long)(29*8+4)*256)>>8); }
        v[e]=(double)tot[e]/(40*20); }
      printf("  vitesses Blinky : normal %.4f, Elroy1 %.4f, Elroy2 %.4f px/tick (attendu 0.9375 / 1.0000 / 1.0625)\n",v[0],v[1],v[2]);
      CHECK(fabs(v[0]-0.9375)<0.01&&fabs(v[1]-1.0)<0.01&&fabs(v[2]-1.0625)<0.01,"vitesses Elroy conformes"); }
    /* ---- 7. tunnel : ralentissement et traversee ---- */
    { w.reset(1,0,0); m.dots_left=244; Ghost&e=*w.ghost[GHOST_BLINKY]; e.phase=GP_ACTIVE; e.mode=GM_SCATTER;
      w.pac.x=(long)4*256; w.pac.y=(long)(14*8+4)*256; e.mode=GM_CHASE;
      e.x=(long)(8*8+4)*256; e.y=(long)(14*8+4)*256; e.dir=DIR_LEFT; e.acc=0; w.waves.set_state(7,GM_CHASE,0xFFFF);
      int minx=999,maxx=-999,tun=0; long pin=0; int tin=0;
      for(int t=0;t<600;t++){ long ox=e.x; w.update_ghosts(&m,1); w.pac.x=(long)4*256;
         int x=e.x>>8; if(x<minx)minx=x; if(x>maxx)maxx=x; if(abs(e.x-ox)>100L*256) tun++;
         if(T(e.x)<=5 && T(e.x)>=0){ pin+=abs((e.x-ox)>>8); tin++; } }
      printf("  tunnel : x de %d a %d, %d traversee(s), vitesse dans la zone %.3f px/tick (attendu 0.40*1.25*... = 0.5)\n",minx,maxx,tun,tin?(double)pin/tin:0);
      CHECK(tun>=1&&minx>=-12,"traversee du tunnel (reapparition de l'autre cote)");
      CHECK(tin&&fabs((double)pin/tin-0.5)<0.12,"vitesse tunnel 40 % (0,5 px/tick a 60 Hz)"); }

    printf("%s\n",fails?"ECHECS":"TOUT OK");
    return fails;
}
