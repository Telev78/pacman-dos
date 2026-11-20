/* SND_SB.CPP - pilote Sound Blaster (DSP 2.00 et plus, son 8 bits mono par DMA en auto-initialisation).
 *
 * Les sons sont des fichiers bruts 8 bits non signes, mono, 11025 Hz (*.RAW a cote de l'executable, produits par
 * TOOLS\WAV2PCM.PY), charges en memoire a l'initialisation. Si un fichier indispensable manque ou si la memoire
 * est insuffisante, init() echoue et SOUND.CPP passe au pilote suivant (AdLib, puis PC Speaker).
 *
 * Lecture : un tampon circulaire de deux moities (HALF octets) est lu en boucle par le DMA ; chaque fin de moitie
 * declenche l'IRQ de la carte, dont le gestionnaire melange la moitie terminee. Deux canaux sont melanges :
 *   effet : un son ponctuel (prioritaire, pleine amplitude)
 *   fond  : la boucle (sirene, fantomes bleus, yeux), a demi-amplitude, qui continue sous les waka
 * Les effets exclusifs (jingle, mort, intermission) coupent la boucle de fond ; elle continue d'avancer en silence.
 * Le melange se fait dans l'IRQ de la carte, avec les interruptions reactivees (le timer du jeu continue).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dos.h>
#include <conio.h>
#include <alloc.h>
#include "sound.h"
#include "config.h"
#include "paths.h"

#define RATE     11025U
#define HALF     256U                    /* octets par moitie du tampon DMA (23 ms) */
#define MAX_LEN  64000U                  /* un son tient dans un segment (pas d'arithmetique huge) */

struct Sample { u8 far* data; u16 len; };
static Sample smp_sfx[SFX_COUNT];
static Sample smp_loop[LOOP_COUNT];

/* fichiers de chaque son (le 2e est ajoute a la suite du premier : la mort = descente + "pop") */
static const char* sfx_file[SFX_COUNT][2] = {
    { 0, 0 }, { "START", 0 }, { "DOT_0", 0 }, { "DOT_1", 0 }, { "FRUIT", 0 }, { "GHOST", 0 },
    { "DEATH_0", "DEATH_1" }, { "EXTEND", 0 }, { "INTERMIS", 0 }
};
static const char* loop_file[LOOP_COUNT] = {
    0, "SIREN0", "SIREN1", "SIREN2", "SIREN3", "SIREN4", "FRIGHT", "EYES"
};
static const u8 sfx_exclusive[SFX_COUNT] = { 0, 1, 0, 0, 0, 0, 1, 0, 1 };   /* coupent la boucle de fond */

/* ------------------------------------------------------------ materiel */
static unsigned base = 0, irq = 0, dma = 1;
static int dsp_ok = 0;

/* Envoie un octet au DSP (attend qu'il soit pret) ; 0 en cas de delai depasse. */
static int dsp_write(u8 v)
{
    u16 t;
    for (t = 0; t < 60000U; t++)
        if (!(inportb(base + 0xC) & 0x80)) { outportb(base + 0xC, v); return 1; }
    return 0;
}
/* Lit un octet du DSP ; -1 en cas de delai depasse. */
static int dsp_read(void)
{
    u16 t;
    for (t = 0; t < 60000U; t++)
        if (inportb(base + 0xE) & 0x80) return inportb(base + 0xA);
    return -1;
}
/* Reinitialise le DSP ; 1 s'il repond 0xAA. */
static int dsp_reset(void)
{
    u16 t;
    outportb(base + 6, 1);
    delay(2);
    outportb(base + 6, 0);
    for (t = 0; t < 100; t++) {
        delay(1);
        if ((inportb(base + 0xE) & 0x80) && inportb(base + 0xA) == 0xAA) return 1;
    }
    return 0;
}

/* Lit la variable d'environnement BLASTER (A = port, I = IRQ, D = canal DMA 8 bits) ; 1 si elle est exploitable. */
static int parse_blaster(void)
{
    const char* e = getenv("BLASTER");
    base = 0; irq = 0; dma = 1;
    if (!e) return 0;
    while (*e) {
        char c = *e++;
        if (c >= 'a' && c <= 'z') c -= 32;
        if (c == 'A') base = (unsigned)strtoul(e, 0, 16);
        else if (c == 'I') irq = (unsigned)strtoul(e, 0, 10);
        else if (c == 'D') dma = (unsigned)strtoul(e, 0, 10);
        while (*e && *e != ' ') e++;
        while (*e == ' ') e++;
    }
    return base != 0 && irq != 0 && dma <= 3;
}

/* Detecte une Sound Blaster utilisable : BLASTER valide, DSP qui repond et version 2.00 ou plus. */
static int sb_detect(void)
{
    int major;
    if (!parse_blaster()) return 0;
    if (!dsp_reset()) return 0;
    dsp_write(0xE1); major = dsp_read(); dsp_read();
    return major >= 2;                           /* l'auto-initialisation date du DSP 2.00 */
}

/* ------------------------------------------------------------ chargement des sons */
static u16 file_size(FILE* f)
{
    long n;
    fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
    return (n > (long)MAX_LEN) ? 0 : (u16)n;
}

/* Charge en memoire un son .RAW (ou deux fichiers a la suite : n1 puis n2) ; retourne 0 s'il est introuvable. */
static int load_raw(Sample* s, const char* n1, const char* n2)
{
    char path[40];
    const char* names[2];
    FILE* f[2];
    u16 sz[2] = { 0, 0 }, total;
    int i;
    names[0] = n1; names[1] = n2;
    s->data = 0; s->len = 0;
    for (i = 0; i < 2; i++) {
        f[i] = 0;
        if (!names[i]) continue;
        sprintf(path, "%s.RAW", names[i]);
        f[i] = open_big(path, (unsigned char)i);
        if (f[i]) sz[i] = file_size(f[i]);
        if (!f[i] || sz[i] == 0) {               /* manquant ou trop long */
            if (f[0]) fclose(f[0]);
            if (f[1]) fclose(f[1]);
            return 0;
        }
    }
    if ((unsigned long)sz[0] + sz[1] > MAX_LEN) { fclose(f[0]); if (f[1]) fclose(f[1]); return 0; }
    total = (u16)(sz[0] + sz[1]);
    s->data = (u8 far*)farmalloc(total);
    if (!s->data) { fclose(f[0]); if (f[1]) fclose(f[1]); return 0; }
    fread(s->data, 1, sz[0], f[0]); fclose(f[0]);
    if (f[1]) { fread(s->data + sz[0], 1, sz[1], f[1]); fclose(f[1]); }
    s->len = total;
    return 1;
}

/* Libere tous les sons charges. */
static void free_samples(void)
{
    int i;
    for (i = 0; i < SFX_COUNT; i++) if (smp_sfx[i].data) { farfree(smp_sfx[i].data); smp_sfx[i].data = 0; smp_sfx[i].len = 0; }
    for (i = 0; i < LOOP_COUNT; i++) if (smp_loop[i].data) { farfree(smp_loop[i].data); smp_loop[i].data = 0; smp_loop[i].len = 0; }
}

/* ------------------------------------------------------------ canaux et melange */
struct Chan {
    const u8 far* data;      /* 0 = inactif */
    u16   len, pos;
    bool8 repeat;
};
static volatile Chan ch_sfx, ch_bg;
static volatile u8 cur_sfx = SFX_NONE, cur_loop = LOOP_NONE;

/* ecrit n octets de ch dans dst. mode : 0 = copie (plein volume), 1 = copie a demi-volume, 2 = ajoute a demi-volume.
   muet : avance sans ecrire. En copie, la fin d'un son non repete est completee par du silence. */
static void chan_fill(volatile Chan* c, u8 far* dst, u16 n, u8 mode, bool8 muet)
{
    const u8 far* d = c->data;
    u16 len = c->len, pos = c->pos;
    u16 i, run;
    int v;
    while (n) {
        run = len - pos;
        if (run > n) run = n;
        if (!muet) {
            const u8 far* s = d + pos;
            if (mode == 0) _fmemcpy(dst, s, run);
            else if (mode == 1) for (i = 0; i < run; i++) dst[i] = (u8)((s[i] >> 1) + 64);
            else for (i = 0; i < run; i++) {
                v = (int)dst[i] + (s[i] >> 1) - 64;
                dst[i] = (u8)(v < 0 ? 0 : (v > 255 ? 255 : v));
            }
            dst += run;
        }
        pos += run; n -= run;
        if (pos >= len) {
            if (c->repeat) pos = 0;
            else {
                c->data = 0;                                 /* fini */
                if (!muet && mode != 2 && n) _fmemset(dst, 0x80, n);
                return;
            }
        }
    }
    c->pos = pos;
}

/* Remplit `n` octets du tampon DMA : l'effet a pleine amplitude, la boucle de fond a demi-amplitude
   (ou coupee par un effet exclusif), ou du silence. */
static void mix_block(u8 far* dst, u16 n)
{
    bool8 wrote = NO;
    if (ch_sfx.data) { chan_fill(&ch_sfx, dst, n, 0, NO); wrote = YES; }
    if (ch_bg.data) {
        bool8 muet = (bool8)(ch_sfx.data && sfx_exclusive[cur_sfx]);
        /* un effet exclusif qui vient de finir dans ce bloc ne coupe pas la fin du bloc : negligeable (23 ms) */
        chan_fill(&ch_bg, dst, n, wrote ? 2 : 1, muet);
        if (!muet) wrote = YES;
    }
    if (!wrote) _fmemset(dst, 0x80, n);
    if (!ch_sfx.data) cur_sfx = SFX_NONE;
}

/* ------------------------------------------------------------ DMA et IRQ */
static u8 far* dma_raw = 0;
static u8 far* dma_buf = 0;
static u32 dma_phys = 0;
static volatile u8 half = 0, in_irq = 0;
static void interrupt (*old_isr)(...);
static u8 saved_mask1, saved_mask2;
static int irq_hooked = 0;

static u8 irq_vec(void) { return (u8)(irq < 8 ? 8 + irq : 0x70 + (irq - 8)); }

/* Interruption de fin de moitie du tampon DMA : acquitte la carte, puis melange la moitie qui vient d'etre jouee
   en laissant les interruptions actives (le timer du jeu continue). */
static void interrupt sb_isr(...)
{
    inportb(base + 0xE);                         /* acquitte le DSP */
    if (irq >= 8) outportb(0xA0, 0x20);
    outportb(0x20, 0x20);
    if (in_irq) return;
    in_irq = 1;
    enable();                                    /* le timer du jeu doit continuer pendant le melange */
    mix_block(dma_buf + (half ? HALF : 0), HALF);   /* la moitie qui vient d'etre jouee */
    half ^= 1;
    disable();
    in_irq = 0;
}

/* Programme le controleur DMA 8 bits : transfert circulaire (auto-initialisation) de `len` octets depuis `phys`. */
static void dma_program(u32 phys, u16 len)
{
    static const u8 pg[4] = { 0x87, 0x83, 0x81, 0x82 };
    unsigned ad = dma * 2, cn = dma * 2 + 1;
    outportb(0x0A, (u8)(4 | dma));
    outportb(0x0C, 0);
    outportb(0x0B, (u8)(0x58 | dma));            /* auto-initialisation, memoire -> peripherique */
    outportb(ad, (u8)(phys & 0xFF)); outportb(ad, (u8)((phys >> 8) & 0xFF));
    outportb(pg[dma], (u8)(phys >> 16));
    outportb(cn, (u8)((len - 1) & 0xFF)); outportb(cn, (u8)((len - 1) >> 8));
    outportb(0x0A, (u8)dma);
}

/* Installe le gestionnaire d'IRQ de la carte et demasque l'interruption. */
static void irq_install(void)
{
    old_isr = getvect(irq_vec());
    setvect(irq_vec(), sb_isr);
    saved_mask1 = inportb(0x21); saved_mask2 = inportb(0xA1);
    if (irq < 8) outportb(0x21, saved_mask1 & ~(1 << irq));
    else { outportb(0xA1, saved_mask2 & ~(1 << (irq - 8))); outportb(0x21, saved_mask1 & ~0x04); }
    irq_hooked = 1;
}
/* Restaure les masques du PIC et le gestionnaire d'origine. */
static void irq_remove(void)
{
    if (!irq_hooked) return;
    outportb(0x21, saved_mask1); outportb(0xA1, saved_mask2);
    setvect(irq_vec(), old_isr);
    irq_hooked = 0;
}

/* ------------------------------------------------------------ interface SoundDriver */
static void stop_dsp(void)
{
    if (!dsp_ok) return;
    dsp_write(0xDA);                             /* sort de l'auto-initialisation (fin du bloc) */
    dsp_write(0xD0);                             /* arrete le DMA */
    dsp_write(0xD3);                             /* haut-parleur coupe */
    outportb(0x0A, (u8)(4 | dma));
    dsp_ok = 0;
}

/* Arrete le DSP et le DMA, retire l'IRQ, libere le tampon et les sons. */
static void sb_shutdown(void)
{
    stop_dsp();
    irq_remove();
    if (base) dsp_reset();
    if (dma_raw) { farfree(dma_raw); dma_raw = 0; }
    free_samples();
}

/* Initialise la carte : charge les sons .RAW, alloue le tampon DMA, programme le DMA et le DSP. Retourne 0 si
   tout va bien ; 1 si la carte ou le jingle de depart manque (le jeu retombe alors sur l'AdLib). */
static int sb_init(void)
{
    int i, ok = 0;
    if (!parse_blaster() || !dsp_reset()) return 1;
    memset((void*)&ch_sfx, 0, sizeof(ch_sfx)); memset((void*)&ch_bg, 0, sizeof(ch_bg));
    cur_sfx = SFX_NONE; cur_loop = LOOP_NONE; half = 0; in_irq = 0;
    for (i = 0; i < SFX_COUNT; i++) { smp_sfx[i].data = 0; smp_sfx[i].len = 0; }
    for (i = 0; i < LOOP_COUNT; i++) { smp_loop[i].data = 0; smp_loop[i].len = 0; }

    /* le jingle est indispensable (son absence = dossier de sons non installe) ; les autres sont facultatifs */
    if (!load_raw(&smp_sfx[SFX_INTRO], sfx_file[SFX_INTRO][0], 0)) { free_samples(); return 1; }
    for (i = 1; i < SFX_COUNT; i++)
        if (i != SFX_INTRO && sfx_file[i][0]) load_raw(&smp_sfx[i], sfx_file[i][0], sfx_file[i][1]);
    for (i = 1; i < LOOP_COUNT; i++)
        if (loop_file[i]) load_raw(&smp_loop[i], loop_file[i], 0);
    for (i = 1; i < SFX_COUNT; i++) if (smp_sfx[i].data) ok++;
    if (ok < 2) { free_samples(); return 1; }

    /* tampon DMA de deux moities, sans chevaucher une frontiere de 64 Ko physique */
    dma_raw = (u8 far*)farmalloc(2UL * HALF * 2UL + 16);
    if (!dma_raw) { free_samples(); return 1; }
    dma_phys = ((u32)FP_SEG(dma_raw) << 4) + FP_OFF(dma_raw);
    if ((dma_phys & 0xFFFFUL) + 2UL * HALF > 0x10000UL) dma_phys = (dma_phys & 0xFFFF0000UL) + 0x10000UL;
    dma_buf = (u8 far*)MK_FP((u16)(dma_phys >> 4), (u16)(dma_phys & 15));
    _fmemset(dma_buf, 0x80, 2 * HALF);

    irq_install();
    dma_program(dma_phys, 2 * HALF);
    dsp_write(0xD1);                             /* haut-parleur actif */
    dsp_write(0x40); dsp_write((u8)(256 - 1000000UL / RATE));
    dsp_write(0x48); dsp_write((u8)((HALF - 1) & 0xFF)); dsp_write((u8)((HALF - 1) >> 8));   /* taille d'une moitie */
    dsp_write(0x1C);                             /* demarre la lecture 8 bits en auto-initialisation */
    dsp_ok = 1;
    return 0;
}

/* Joue un effet sonore (remplace l'effet en cours). */
static void sb_play(u8 id)
{
    if (id == SFX_NONE || id >= SFX_COUNT || !smp_sfx[id].data) return;
    disable();
    ch_sfx.data = smp_sfx[id].data; ch_sfx.len = smp_sfx[id].len; ch_sfx.pos = 0; ch_sfx.repeat = NO;
    cur_sfx = id;
    enable();
}

/* Change la boucle de fond (sans la relancer si c'est deja elle). */
static void sb_loop(u8 loop)
{
    if (loop >= LOOP_COUNT) loop = LOOP_NONE;
    if (loop == cur_loop) return;                /* deja en cours : ne pas relancer */
    disable();
    cur_loop = loop;
    if (loop == LOOP_NONE || !smp_loop[loop].data) ch_bg.data = 0;
    else { ch_bg.data = smp_loop[loop].data; ch_bg.len = smp_loop[loop].len; ch_bg.pos = 0; ch_bg.repeat = YES; }
    enable();
}

/* Arrete l'effet et la boucle de fond. */
static void sb_stop(void)
{
    disable();
    ch_sfx.data = 0; ch_bg.data = 0;
    cur_sfx = SFX_NONE; cur_loop = LOOP_NONE;
    enable();
}

static void sb_tick(void) {}                     /* tout se passe dans l'IRQ de la carte */

bool8 snd_sblaster_busy(void) { return ch_sfx.data ? YES : NO; }

const SoundDriver snd_sblaster = {
    "sb", sb_detect, sb_init, sb_shutdown,
    sb_play, sb_loop, sb_stop, sb_tick
};
