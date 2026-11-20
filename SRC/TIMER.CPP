/* TIMER.CPP */
#include <dos.h>
#include <conio.h>
#include "config.h"
#include "timer.h"
#include "vga_modx.h"

#define PIT_CLOCK 1193182UL

long tick_hz_x100 = TICK_HZ_X100;

static void interrupt (*old_isr)(...) = 0;
static volatile u32 ticks = 0;
static volatile TimerCallback callback = 0;
static u16 divisor = 0;
static unsigned long acc = 0;
static bool8 installed = NO;

/* mode 0x34 = rate generator (compteur 1 -> N, une seule traversee par periode :
   permet de lire le temps avec une resolution de 0,84 microseconde) ;
   mode 0x36 = onde carree, valeur d'origine du BIOS */
static void set_pit(u16 div, u8 mode)
{
    outportb(0x43, mode);
    outportb(0x40, div & 0xFF);
    outportb(0x40, div >> 8);
}

/* Interruption du timer (INT 08h) : compte les ticks, appelle le rappel du son, et chaine l'horloge DOS
   d'origine a 18,2 Hz. */
static void interrupt timer_isr(...)
{
    ticks++;
    if (callback) callback();

    acc += divisor;
    if (acc >= 65536UL) {                 /* chaine l'horloge DOS a ~18.2 Hz */
        acc -= 65536UL;
        old_isr();                        /* l'ancien handler envoie l'EOI */
    } else {
        outportb(0x20, 0x20);
    }
}

/* Reprogramme le timer a `hz` Hz et installe le gestionnaire. */
void timer_init(u16 hz)
{
    if (installed) return;
    divisor = (u16)(PIT_CLOCK / hz);
    acc = 0;
    ticks = 0;
    old_isr = getvect(0x08);
    disable();
    setvect(0x08, timer_isr);
    set_pit(divisor, 0x34);
    enable();
    installed = YES;
}

/* Remet le timer a 18,2 Hz et restaure le gestionnaire d'origine. */
void timer_close(void)
{
    if (!installed) return;
    disable();
    set_pit(0, 0x36);                     /* diviseur 65536 = 18.2 Hz d'origine */
    setvect(0x08, old_isr);
    enable();
    installed = NO;
}

/* Definit la fonction appelee a chaque tick du timer (le son). */
void timer_set_callback(TimerCallback cb)
{
    disable();
    callback = cb;
    enable();
}

/* Nombre de ticks du timer depuis son installation. */
u32 timer_ticks(void)
{
    u32 t;
    disable();
    t = ticks;
    enable();
    return t;
}

/* Temps ecoule en tops de l'horloge du PIT (1,19 MHz), lecture precise entre deux ticks. */
u32 timer_clocks(void)
{
    u32 t;
    u16 cnt;
    u8 irr;

    disable();
    t = ticks;
    outportb(0x43, 0x00);                 /* fige le compteur du canal 0 */
    cnt = inportb(0x40);
    cnt |= (u16)inportb(0x40) << 8;
    outportb(0x20, 0x0A);                 /* OCW3 : lire IRR du PIC */
    irr = inportb(0x20);
    enable();

    if ((irr & 1) && cnt > divisor / 2)   /* IRQ0 en attente : le tick n'est pas encore compte */
        t++;
    return t * (u32)divisor + (u32)(divisor - cnt);
}

/* Mesure la frequence reelle du rafraichissement (chronometre 24 vsync au PIT) et la stocke dans tick_hz_x100. */
void timing_calibrate(void)
{
    u32 c0, c1, dt, hz100;
    int i;

    vga_wait_vsync();
    vga_wait_vsync();
    c0 = timer_clocks();
    for (i = 0; i < 24; i++)
        vga_wait_vsync();
    c1 = timer_clocks();
    dt = c1 - c0;
    if (dt == 0) return;

    hz100 = (24UL * 100UL * PIT_CLOCK) / dt;
    if (hz100 >= 4500UL && hz100 <= 8000UL)     /* valeur plausible, sinon on garde le defaut */
        tick_hz_x100 = (long)hz100;
}
