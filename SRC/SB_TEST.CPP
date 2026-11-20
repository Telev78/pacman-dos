/* SB_TEST.CPP - test de la Sound Blaster (option /SB[:FICHIER.RAW]). Aucun asset requis.
 *
 * Verifie, dans l'ordre : variable BLASTER, reset du DSP, version, IRQ (commande F2h), puis joue un son 8 bits
 * par DMA mono-coup (canal 8 bits de BLASTER, IRQ de fin de transfert). Sans fichier, joue un la 440 Hz d'une
 * seconde. Le fichier est un son brut 8 bits non signe mono a 11025 Hz (voir TOOLS\WAV2PCM.PY), 60000 octets max.
 * Le compte rendu est affiche et ecrit dans SBTEST.TXT. Ce test sert a valider le materiel (ports, IRQ, DMA)
 * avant d'ecrire le vrai pilote : il n'utilise ni le timer du jeu ni le mode graphique.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dos.h>
#include <conio.h>
#include <alloc.h>
#include "pmtypes.h"
#include "sb_test.h"
#include "paths.h"

#define RATE 11025U

static FILE* rep;
/* Affiche une ligne a l'ecran et l'ecrit aussi dans le compte rendu. */
static void say(const char* fmt, long a, long b)
{
    char buf[100];
    sprintf(buf, fmt, a, b);
    printf("%s\n", buf);
    if (rep) fprintf(rep, "%s\n", buf);
}
static void say0(const char* s) { printf("%s\n", s); if (rep) fprintf(rep, "%s\n", s); }

static unsigned base = 0, irq = 0, dma = 1;

/* ------------------------------------------------------------ DSP */
static int dsp_write(u8 v)
{
    u16 t;
    for (t = 0; t < 60000U; t++)
        if (!(inportb(base + 0xC) & 0x80)) { outportb(base + 0xC, v); return 1; }
    return 0;
}
/* Lit un octet du DSP (attend qu'il soit pret) ; -1 en cas de delai depasse. */
static int dsp_read(void)
{
    u16 t;
    for (t = 0; t < 60000U; t++)
        if (inportb(base + 0xE) & 0x80) return inportb(base + 0xA);
    return -1;
}
/* Reinitialise le DSP au port donne ; YES s'il repond 0xAA. */
static int dsp_reset(unsigned port)
{
    u16 t;
    outportb(port + 6, 1);
    delay(2);
    outportb(port + 6, 0);
    for (t = 0; t < 100; t++) {
        delay(1);
        if ((inportb(port + 0xE) & 0x80) && inportb(port + 0xA) == 0xAA) return 1;
    }
    return 0;
}

/* ------------------------------------------------------------ IRQ */
static volatile u16 irq_count = 0;
static void interrupt (*old_isr)(...);
static u8 irq_vec(void) { return (u8)(irq < 8 ? 8 + irq : 0x70 + (irq - 8)); }

/* Interruption de la carte : compte les IRQ, acquitte le DSP et le PIC. */
static void interrupt sb_isr(...)
{
    irq_count++;
    inportb(base + 0xE);                 /* acquitte le DSP (8 bits) */
    if (irq >= 8) outportb(0xA0, 0x20);
    outportb(0x20, 0x20);
}

static u8 saved_mask1, saved_mask2;
/* Installe le gestionnaire d'IRQ et demasque l'interruption de la carte. */
static void irq_install(void)
{
    old_isr = getvect(irq_vec());
    setvect(irq_vec(), sb_isr);
    saved_mask1 = inportb(0x21); saved_mask2 = inportb(0xA1);
    if (irq < 8) outportb(0x21, saved_mask1 & ~(1 << irq));
    else { outportb(0xA1, saved_mask2 & ~(1 << (irq - 8))); outportb(0x21, saved_mask1 & ~0x04); }
}
/* Restaure les masques du PIC et le gestionnaire d'origine. */
static void irq_remove(void)
{
    outportb(0x21, saved_mask1); outportb(0xA1, saved_mask2);
    setvect(irq_vec(), old_isr);
}

/* Attend jusqu'a `ms` millisecondes qu'une nouvelle IRQ arrive. */
static int wait_irq(u16 before, u16 ms)
{
    u16 t;
    for (t = 0; t < ms / 5; t++) { if (irq_count != before) return 1; delay(5); }
    return irq_count != before;
}

/* ------------------------------------------------------------ BLASTER */
static int parse_blaster(void)
{
    const char* e = getenv("BLASTER");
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
    return base != 0;
}

/* ------------------------------------------------------------ DMA 8 bits */
static void dma_program(u32 phys, u16 len)
{
    static const u8 pg[4]  = { 0x87, 0x83, 0x81, 0x82 };
    unsigned ad = dma * 2, cn = dma * 2 + 1;
    outportb(0x0A, (u8)(4 | dma));                 /* masque le canal */
    outportb(0x0C, 0);                             /* remet a zero la bascule octet bas/haut */
    outportb(0x0B, (u8)(0x48 | dma));              /* mono-coup, memoire -> peripherique */
    outportb(ad, (u8)(phys & 0xFF)); outportb(ad, (u8)((phys >> 8) & 0xFF));
    outportb(pg[dma], (u8)(phys >> 16));
    outportb(cn, (u8)((len - 1) & 0xFF)); outportb(cn, (u8)((len - 1) >> 8));
    outportb(0x0A, (u8)dma);                       /* demasque */
}
/* Octets restant a transferer sur le canal DMA (lecture du compteur du controleur). */
static u16 dma_remaining(void)
{
    unsigned cn = dma * 2 + 1;
    u8 lo, hi;
    outportb(0x0C, 0);
    lo = inportb(cn); hi = inportb(cn);
    return (u16)(lo | (hi << 8));
}

/* ------------------------------------------------------------ test */
void run_sb_test(const char* file)
{
    unsigned p;
    int major, minor, found = 0, ok;
    u8 far* raw;
    u8 far* buf;
    u32 phys;
    u16 len = 0, n, before;
    unsigned long ms;

    rep = fopen(app_path("SBTEST.TXT"), "w");
    say0("=== Test Sound Blaster ===");

    if (parse_blaster()) {
        say("BLASTER : base %lXh", (long)base, 0);
        say("          IRQ %ld, DMA %ld", (long)irq, (long)dma);
    } else {
        say0("Variable BLASTER absente : recherche aux ports 210h-280h, IRQ 7, DMA 1.");
        irq = 7; dma = 1; base = 0;
        for (p = 0x210; p <= 0x280 && !found; p += 0x10) if (dsp_reset(p)) { base = p; found = 1; }
        if (!found) { say0("ECHEC : aucun DSP trouve."); goto done; }
    }
    if (!dsp_reset(base)) { say("ECHEC : le DSP ne repond pas au port %lXh.", (long)base, 0); goto done; }
    say0("Reset DSP : ok (reponse AAh)");

    dsp_write(0xE1); major = dsp_read(); minor = dsp_read();
    say("DSP version %ld.%02ld", (long)major, (long)minor);
    if (major < 2) say0("Attention : DSP 1.x, le mono-coup 8 bits est le seul mode disponible.");
    if (irq == 0 || dma > 3) { say0("ECHEC : IRQ ou DMA invalide (DMA 16 bits non gere)."); goto done; }

    irq_install();
    before = irq_count;
    dsp_write(0xF2);                               /* demande une IRQ au DSP */
    ok = wait_irq(before, 500);
    say("Test IRQ %ld (commande F2h)...", (long)irq, 0);
    say0(ok ? "  -> IRQ recue : ok" : "  -> AUCUNE IRQ recue : verifier BLASTER (I) et la config de la carte");
    if (!ok) { irq_remove(); goto done; }

    raw = (u8 far*)farmalloc(2UL * 61000UL);
    if (!raw) { say0("ECHEC : memoire insuffisante pour le tampon DMA."); irq_remove(); goto done; }
    phys = ((u32)FP_SEG(raw) << 4) + FP_OFF(raw);
    if ((phys & 0xFFFFUL) + 60000UL > 0x10000UL) phys = (phys & 0xFFFF0000UL) + 0x10000UL;   /* pas de page de 64 Ko a cheval */
    buf = (u8 far*)MK_FP((u16)(phys >> 4), (u16)(phys & 15));

    if (file) {
        FILE* f = fopen(file, "rb");
        if (!f) { say0("Fichier introuvable : son de test a la place."); }
        else { len = (u16)fread(buf, 1, 60000U, f); fclose(f); }
    }
    if (len == 0) {                                /* la 440 Hz carre, 1 s */
        for (n = 0; n < RATE; n++) buf[n] = (u8)((((unsigned long)n * 880UL / RATE) & 1) ? 0xB0 : 0x50);
        len = RATE;
    }
    ms = (unsigned long)len * 1000UL / RATE;
    say("Lecture de %ld octets (%ld ms) a 11025 Hz...", (long)len, (long)ms);

    before = irq_count;
    dma_program(phys, len);
    dsp_write(0xD1);                               /* haut-parleur actif */
    dsp_write(0x40); dsp_write((u8)(256 - 1000000UL / RATE));    /* constante de temps */
    dsp_write(0x14); dsp_write((u8)((len - 1) & 0xFF)); dsp_write((u8)((len - 1) >> 8));   /* 8 bits mono-coup */
    ok = wait_irq(before, (u16)(ms + 1500));
    say("Compteur DMA restant : %ld (65535 = transfert termine)", (long)dma_remaining(), 0);
    say0(ok ? "IRQ de fin de transfert recue : ok" : "ECHEC : pas d'IRQ de fin (le DMA ne tourne pas ?).");
    dsp_write(0xD3);                               /* haut-parleur coupe */
    farfree(raw);
    irq_remove();
    say0(ok ? "RESULTAT : Sound Blaster utilisable pour le pilote." : "RESULTAT : echec, voir ci-dessus.");
done:
    if (rep) { fclose(rep); rep = 0; printf("(compte rendu ecrit dans SBTEST.TXT)\n"); }
}
