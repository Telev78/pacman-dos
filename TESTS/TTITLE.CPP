#include <stdio.h>
#include <string.h>
#include "pmtypes.h"
#include "config.h"
#include "assets.h"
#include "blit.h"
bool8 render_debug=0;
struct Clip2{int a;}; static const Clip clip_screen={0,0,SCREEN_W,SCREEN_H};
static unsigned char img[270][360]; static int fills=0;
void vga_fill_rect(u16,u16,int,int,int,int,u8){fills++;}
void render_text(u16,int,int,const char*,u8){printf("TEXT fallback\n");}
void blit_sprite(u16,u16,int x,int y,const Sprite*s,const Clip*,bool8){for(int j=0;j<s->h;j++)for(int i=0;i<s->w;i++)img[y+j][x+i]=s->px[j*s->stride+i];}
#define TITLE_BAND 8
static u8 title_buf[2][180 * TITLE_BAND];

void render_title_screen(u16 page)
{
    FILE* f;
    char magic[2];
    u16 w, h, y, row, k;
    Sprite spr;
    int ok = 0;

    vga_fill_rect(page, BYTES_PER_LINE, 0, 0, SCREEN_W, SCREEN_H, COL_BLACK2);
    f = render_debug ? 0 : fopen("ASSETS\\TITLE.DAT", "rb");
    if (f) {
        if (fread(magic, 1, 2, f) == 2 && magic[0] == 'P' && magic[1] == 'M' &&
            fread(&w, 2, 1, f) == 1 && fread(&h, 2, 1, f) == 1 && w == SCREEN_W && h == SCREEN_H) ok = 1;
        for (y = 0; ok && y < h; y += TITLE_BAND) {
            u16 n = (u16)(h - y < TITLE_BAND ? h - y : TITLE_BAND);
            for (row = 0; row < n; row++) {
                if (fread(title_buf[0] + row * 180, 1, 180, f) != 180 ||
                    fread(title_buf[1] + row * 180, 1, 180, f) != 180) { ok = 0; break; }
            }
            if (!ok) break;
            for (k = 0; k < 2; k++) {
                spr.w = 180; spr.h = (u8)n; spr.stride = 180; spr.px = title_buf[k];
                blit_sprite(page, BYTES_PER_LINE, (int)k * 180, (int)y, &spr, &clip_screen, YES);
            }
        }
        fclose(f);
    }
    if (!ok) {
        render_text(page, 140, 120, "PAC-MAN DOS", COL_YELLOW);
    }
}

int main(){ chdir_hack: ; render_title_screen(0); FILE*f=fopen("TITLE.DAT","rb"); unsigned char hd[6]; fread(hd,1,6,f); static unsigned char ref[270][360]; fread(ref,1,97200,f); printf("identique: %d\n",memcmp(ref,img,97200)==0); }
