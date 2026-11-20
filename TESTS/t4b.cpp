#include <stdio.h>
#include <stdlib.h>
#include "world.h"
#include "levels.h"
long tick_hz_x100 = 5600;
static int fails=0;
#define CHECK(c,msg) do{ if(!(c)){printf("FAIL: %s\n",msg);fails++;} else printf("ok   : %s\n",msg);}while(0)

/* place Pac-Man en (px,py) centre, direction d, puis un tick avec la demande want */
static void place(World*w,int px,int py,u8 d){ w->reset(1,0,0); w->pac.x=(long)px*256; w->pac.y=(long)py*256; w->pac.dir=d; w->pac.stall=0; w->pac.acc=0; w->pac.last_tx=px>>3; w->pac.last_ty=py>>3; }

int main(){
    if(maze_load()){puts("load fail");return 1;}
    MazeState m; maze_state_reset(&m);
    World w;
    /* Rangee 23 (haut du depart) : couloir horizontal ; ouverture vers le haut ? cherchons une intersection : col 6 (x=52), ligne 23 est une intersection vers haut/bas ? */
    int ty=26; /* ligne 26 : couloir bas */
    /* trouve une colonne ou la tuile du dessus (ty-1) est libre, sur la ligne ty libre */
    int col=-1; for(int c=2;c<26;c++) if(!maze_is_wall(c,ty)&&!maze_is_wall(c,ty-1)&&!maze_is_wall(c-1,ty)&&!maze_is_wall(c+1,ty)){col=c;break;}
    printf("intersection testee : col %d ligne %d (centre x=%d)\n",col,ty,col*8+4);
    int cx=col*8+4, cy=ty*8+4;
    /* Fenetre : vers la droite, demande Haut. Accepte des px&7==0 (4 avant le centre) */
    for(int off=-6; off<=5; off++){
        place(&w,cx+off,cy,DIR_RIGHT);
        w.pac.update(&m,DIR_UP,1,NO);
        int turned = (w.pac.dir==DIR_UP);
        printf("  offset %+d : %s\n",off,turned?"vire":"continue");
    }
    place(&w,cx-4,cy,DIR_RIGHT); w.pac.update(&m,DIR_UP,1,NO); CHECK(w.pac.dir==DIR_UP,"virage accepte a 4 px avant le centre");
    place(&w,cx-5,cy,DIR_RIGHT); w.pac.update(&m,DIR_UP,1,NO); CHECK(w.pac.dir==DIR_RIGHT,"virage refuse a 5 px avant le centre");
    place(&w,cx+3,cy,DIR_RIGHT); w.pac.update(&m,DIR_UP,1,NO); CHECK(w.pac.dir==DIR_UP,"virage accepte a 3 px apres le centre");
    place(&w,cx+4,cy,DIR_RIGHT); w.pac.update(&m,DIR_UP,1,NO); CHECK(w.pac.dir==DIR_RIGHT,"virage refuse a 4 px apres le centre");
    /* recentrage obligatoire : apres un virage anticipe, y centre mais x decale : un nouveau virage (gauche/droite) est refuse tant que x n'est pas centre */
    place(&w,cx-3,cy,DIR_RIGHT); w.pac.want_dir=DIR_UP; w.pac.update(&m,DIR_UP,1,NO);
    /* maintenant dir=UP, x decale de -3 -> recentrage 1px/pas */
    CHECK(w.pac.dir==DIR_UP && ((w.pac.x>>8)&7)!=4,"apres virage anticipe : axe x pas encore centre");
    u8 dbefore=w.pac.dir; w.pac.update(&m,DIR_RIGHT,1,NO);
    CHECK(w.pac.dir==dbefore,"virage refuse tant que l'axe n'est pas recentre");
    /* demi-tour partout */
    place(&w,cx+1,cy,DIR_RIGHT); w.pac.update(&m,DIR_LEFT,1,NO); CHECK(w.pac.dir==DIR_LEFT,"demi-tour accepte");
    /* arret contre un mur : couloir ligne 26, mur en bout */
    place(&w,8*1+4,cy,DIR_LEFT); long x0; for(int i=0;i<40;i++){ x0=w.pac.x; w.pac.update(&m,DIR_NONE,1,NO);} 
    printf("  arret : x=%ld y=%ld\n",w.pac.x>>8,w.pac.y>>8);
    CHECK(!maze_is_wall((int)(w.pac.x>>11),(int)(w.pac.y>>11)),"Pac-Man ne rentre pas dans un mur");
    /* phases */
    CHECK(phase_ticks(1,0)==ticks_from_tenths(70),"phase 0 niveau 1 = 7 s");
    CHECK(phase_ticks(2,6)==1,"Scatter 4 niveaux 2+ = 1 tick");
    CHECK(phase_ticks(5,6)==1,"Scatter 4 niveau 5 = 1 tick");
    CHECK(phase_ticks(1,6)==ticks_from_tenths(50),"Scatter 4 niveau 1 = 5 s");
    CHECK(phase_ticks(1,7)==0xFFFF,"Chase 4 infinie");
    CHECK(ticks_from_frames60(60)==56,"60 images a 60 Hz = 1 s = 56 ticks");
    CHECK(speed_fp(80)>=4096*1000/1000-300,"vitesse 80 % ~ 1,07 px/tick");
    printf("speed_fp(100)=%u (=%.3f px/tick)\n",speed_fp(100),speed_fp(100)/4096.0);
    printf("%s\n",fails?"ECHECS":"TOUT OK");
    return fails;
}
