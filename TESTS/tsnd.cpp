#include <stdio.h>
#include "sound.h"
int g_cmd=0,g_div=0,g_on=0,g_div_lo=0,g_have_lo=0; int fails=0;
#define CHECK(c,m) do{ if(c) printf("ok   : %s\n",m); else {printf("FAIL: %s\n",m); fails++;} }while(0)
extern bool8 snd_speaker_busy(void);
static int hz(){ return g_on && g_div ? (int)(1193182L/g_div) : 0; }
int main(){
    snd_speaker.init();
    /* duree des effets */
    int ids[]={SFX_INTRO,SFX_WAKA1,SFX_WAKA2,SFX_EAT_FRUIT,SFX_EAT_GHOST,SFX_DEATH,SFX_EXTRA_LIFE};
    const char* nm[]={"intro","waka1","waka2","fruit","fantome","mort","vie bonus"};
    int exp_[]={506,6,6,46,63,352,236};
    for(int i=0;i<7;i++){ snd_speaker.play(ids[i]); int n=0; while(snd_speaker_busy()&&n<2000){ snd_speaker.tick(); n++; }
        char b[80]; sprintf(b,"duree %s = %d ticks (attendu %d)",nm[i],n,exp_[i]); CHECK(n==exp_[i],b); }
    snd_speaker.stop_all(); CHECK(!g_on,"stop_all : haut-parleur coupe");
    /* sirenes : min / max / periode */
    int per[]={48,44,40,36,32}, mn[]={423,528,633,787,940}, mx[]={937,1114,1266,1440,1591};
    for(int s=0;s<5;s++){
        snd_speaker.set_loop(LOOP_SIREN1+s); int lo=99999,hi=0; int f0=hz();
        int back=-1;
        for(int t=1;t<=3*per[s];t++){ snd_speaker.tick(); int f=hz(); if(f<lo)lo=f; if(f>hi)hi=f; if(t==per[s]) back=f; }
        char b[100]; sprintf(b,"sirene %d : debut %d, min %d, max %d, meme valeur apres 1 periode (%d)",s,f0,lo,hi,back);
        CHECK(f0>=mn[s]-4&&f0<=mn[s]+4&&hi>=mx[s]-30&&hi<=mx[s]+30&&back>=f0-30&&back<=f0+30,b);
    }
    /* un effet masque la boucle, qui reste en phase */
    snd_speaker.stop_all(); snd_speaker.set_loop(LOOP_SIREN1);
    int ref[200]; for(int t=0;t<100;t++){ ref[t]=hz(); snd_speaker.tick(); }
    snd_speaker.stop_all(); snd_speaker.set_loop(LOOP_SIREN1); snd_speaker.play(SFX_WAKA1);
    for(int t=0;t<6;t++) snd_speaker.tick();  /* waka fini */
    CHECK(!snd_speaker_busy()&&hz()==ref[6],"apres un effet, la sirene reprend la ou elle en etait");
    /* relancer la meme boucle ne la redemarre pas */
    for(int t=0;t<10;t++) snd_speaker.tick(); int before=hz(); snd_speaker.set_loop(LOOP_SIREN1); CHECK(hz()==before,"set_loop identique : pas de redemarrage");
    snd_speaker.set_loop(LOOP_NONE); CHECK(!g_on,"LOOP_NONE : silence");
    /* yeux et fantomes bleus */
    snd_speaker.set_loop(LOOP_EYES); int e0=hz(); CHECK(e0>=2480&&e0<=2500,"yeux : 2488 Hz au depart"); for(int t=0;t<2;t++) snd_speaker.tick(); CHECK(hz()>=2338&&hz()<=2356,"yeux : marche suivante");
    snd_speaker.set_loop(LOOP_FRIGHT); CHECK(hz()==563,"fantomes bleus : 563 Hz au depart");
    int gap=0; for(int t=0;t<40;t++){ snd_speaker.tick(); if(!g_on) gap++; } CHECK(gap>=6,"fantomes bleus : silences entre les rampes");
    snd_speaker.stop_all(); snd_speaker.set_loop(LOOP_SIREN1); g_cmd=0; for(int k=0;k<96;k++) snd_speaker.tick();
    CHECK(g_cmd==0,"sirene : aucune commande 0xB6 pendant le glissando (pas de claquements)");
    printf(fails?"ECHEC %d\n":"TOUT OK\n",fails); return fails;
}
