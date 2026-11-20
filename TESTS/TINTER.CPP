#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pmtypes.h"
#include "assets.h"
#include "intermis.h"
#include "input.h"
#include "sound.h"
#include "config.h"
static unsigned char fb[270][224];
struct Img{int w,h; unsigned char*px;};
static Img load(const char*p){Img i; FILE*f=fopen(p,"rb"); unsigned char hd[6]; fread(hd,1,6,f); i.w=hd[2]|hd[3]<<8; i.h=hd[4]|hd[5]<<8; i.px=(unsigned char*)malloc(i.w*i.h); fread(i.px,1,i.w*i.h,f); fclose(f); return i;}
static Img pac,gh,inter,life; static int sounds=0, band=0;
static void blit(const unsigned char*px,int stride,int w,int h,int x,int y){
  for(int j=0;j<h;j++)for(int i=0;i<w;i++){int X=x+i,Y=y+j; if(X<0||X>=224||Y<3||Y>=251)continue; unsigned char v=px[j*stride+i]; if(v)fb[Y][X]=v;}}
void render_draw_sprite(u16,const Sprite*s,int cx,int cy){blit(s->px,s->stride,s->w,s->h,cx-(s->w>>1),cy-(s->h>>1));}
void render_pac_sprite(u8 dir,u8 frame,Sprite*o){int idx=(frame==0)?2:dir*5+(2-frame); int cols=pac.w/16; o->w=16;o->h=16;o->stride=pac.w;o->px=pac.px+(idx/cols)*16*pac.w+(idx%cols)*16;}
void render_draw_ghost(u16 pg,u8 g,u8 kind,u8 dir,u8 frame,int cx,int cy){Sprite s;int idx; if(kind==0)idx=g*8+dir*2+(frame&1); else if(kind==1)idx=32+(frame&1); else idx=34+(frame&1); int cols=gh.w/16; s.w=16;s.h=16;s.stride=gh.w;s.px=gh.px+(idx/cols)*16*gh.w+(idx%cols)*16; render_draw_sprite(pg,&s,cx,cy);}
void render_draw_inter(u16 pg,int sx,int sy,int w,int h,int cx,int cy){Sprite s;s.w=w;s.h=h;s.stride=inter.w;s.px=inter.px+sy*inter.w+sx;render_draw_sprite(pg,&s,cx,cy);}
void render_begin(u16){ for(int y=3;y<251;y++) memset(fb[y],1,224); }
void render_lives(u16,int){ band++; for(int y=251;y<270;y++) memset(fb[y],1,224); }
void render_level_indicator(u16,u8 lvl){ for(int i=0;i<(lvl<7?lvl:7);i++) for(int y=251;y<267;y++) for(int x=0;x<16;x++) fb[y][192-i*16+x]=13; }
void render_clear_maze_cache(void){}
bool8 key_pressed_edge(u8){return NO;}
void sound_set_loop(u8){}
void sound_play(u8 s){sounds++; printf("  son %u joue a l'image\n",s);}
extern long tick_hz_x100;
int main(int argc,char**argv){
  pac=load("ASSETS/PACMAN.DAT"); gh=load("ASSETS/GHOSTS.DAT"); inter=load("ASSETS/INTER.DAT");
  int id=atoi(argv[1]); int lvl=atoi(argv[2]);
  intermission_start(id,lvl);
  FILE*o=fopen(argv[3],"wb"); int n=0; int dump[40]; int nd=0; for(int i=4;i<argc;i++)dump[nd++]=atoi(argv[i]);
  int frame=0; while(intermission_update()){ frame++; intermission_draw(0); for(int k=0;k<nd;k++) if(dump[k]==frame){fwrite(fb,1,sizeof fb,o);n++;} }
  frame++; printf("fin a l'image %d (frames dumpees %d, son %d)\n",frame,n,sounds); fclose(o);
}
