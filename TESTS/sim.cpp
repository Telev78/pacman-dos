#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "world.h"
#include "levels.h"
long tick_hz_x100 = 5600;

static const int DXT[4]={1,-1,0,0}, DYT[4]={0,0,-1,1};
static bool passable(int tx,int ty){ return !(maze_terrain(tx,ty)&(T_WALL|T_DOOR)); }

/* BFS : direction a prendre depuis la tuile (sx,sy) vers la gomme la plus proche */
static int bfs_dir(const MazeState& m,int sx,int sy,int cur)
{
    static int dist[MAZE_H][MAZE_W], first[MAZE_H][MAZE_W];
    int qx[2000],qy[2000],h=0,t=0,i,d;
    for(int y=0;y<MAZE_H;y++)for(int x=0;x<MAZE_W;x++)dist[y][x]=-1;
    dist[sy][sx]=0;qx[t]=sx;qy[t]=sy;t++;first[sy][sx]=-1;
    while(h<t){
        int x=qx[h],y=qy[h];h++;
        if(!(x==sx&&y==sy)&&m.food[y][x]) return first[y][x];
        for(d=0;d<4;d++){
            int nx=x+DXT[d],ny=y+DYT[d];
            if(ny==14){ if(nx<0)nx=MAZE_W-1; else if(nx>=MAZE_W)nx=0; }
            if(nx<0||nx>=MAZE_W||ny<0||ny>=MAZE_H)continue;
            if(!passable(nx,ny)||dist[ny][nx]>=0)continue;
            dist[ny][nx]=dist[y][x]+1;
            first[ny][nx]=(x==sx&&y==sy)?d:first[y][x];
            qx[t]=nx;qy[t]=ny;t++;
        }
    }
    return DIR_NONE;
}

int main()
{
    if(maze_load()){printf("load fail\n");return 1;}
    MazeState m; maze_state_reset(&m);
    printf("dots_total=%u\n",m.dots_total);
    World w; w.reset(1,0,0);
    int ticks=0, eaten=0, bad=0, stuck=0, wraps=0; long lastx=w.pac.x;
    int blocked_run=0;
    while(m.dots_left && ticks<40000){
        int tx=(int)(w.pac.x>>11), ty=(int)(w.pac.y>>11);
        int sx=tx<0?0:(tx>=MAZE_W?MAZE_W-1:tx);
        int want=bfs_dir(m,sx,ty,w.pac.dir);
        long px0=w.pac.x, py0=w.pac.y;
        u8 f=w.pac.update(&m,want,1,NO);
        if(f)eaten++;
        tx=(int)(w.pac.x>>11); ty=(int)(w.pac.y>>11);
        if(tx>=0&&tx<MAZE_W && maze_is_wall(tx,ty)){ bad++; if(bad<5)printf("WALL at tick %d tile %d,%d px %ld,%ld\n",ticks,tx,ty,w.pac.x>>8,w.pac.y>>8);}
        if(w.pac.x<-12L*256||w.pac.x>244L*256) {bad++;}
        if(labs(w.pac.x-lastx)>100L*256) wraps++;
        lastx=w.pac.x;
        if(w.pac.x==px0&&w.pac.y==py0&&!w.pac.stall){ if(++blocked_run>30){stuck++;blocked_run=0;} } else blocked_run=0;
        ticks++;
    }
    printf("ticks=%d eaten=%d dots_left=%u bad=%d stuck=%d wraps=%d\n",ticks,eaten,m.dots_left,bad,stuck,wraps);
    /* temps equivalent a 56 Hz */
    printf("duree ~ %.1f s a 56 Hz\n", ticks/56.0);
    printf("speed_fp(80)=%u -> %.3f px/tick ; ticks_from_tenths(20)=%u\n", speed_fp(80), speed_fp(80)/4096.0, ticks_from_tenths(20));
    return (m.dots_left||bad||stuck)?2:0;
}
