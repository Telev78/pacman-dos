/* INPUT.CPP */
#include <dos.h>
#include <conio.h>
#include "input.h"

static void interrupt (*old_isr)(...) = 0;
static volatile u8 keys[256];          /* [scan] principal, [128+scan] etendu */
static volatile u8 edges[256];
static volatile u8 last_dir = DIR_NONE;
static volatile bool8 ext_prefix = NO;
static bool8 installed = NO;

/* Direction correspondant a un code de touche fleche (DIR_NONE sinon). */
static u8 dir_of(u8 scan)
{
    switch (scan) {
        case SC_UP:    return DIR_UP;
        case SC_DOWN:  return DIR_DOWN;
        case SC_LEFT:  return DIR_LEFT;
        case SC_RIGHT: return DIR_RIGHT;
    }
    return DIR_NONE;
}

/* Interruption clavier (INT 09h) : tient a jour l'etat des touches (prefixe E0 compris) et les fronts de
   pression, memorise la derniere fleche pressee, puis envoie l'EOI au PIC. */
static void interrupt key_isr(...)
{
    u8 code = inportb(0x60);
    u8 scan, idx, d;

    if (code == 0xE0) {
        ext_prefix = YES;
    } else {
        scan = code & 0x7F;
        idx = ext_prefix ? (u8)(128 + scan) : scan;
        if (code & 0x80) {
            keys[idx] = 0;
        } else {
            if (!keys[idx]) edges[idx] = 1;
            keys[idx] = 1;
            d = dir_of(scan);
            if (d != DIR_NONE) last_dir = d;
        }
        ext_prefix = NO;
    }
    outportb(0x20, 0x20);              /* EOI ; on ne chaine pas le BIOS */
}

/* Installe le gestionnaire du clavier. */
void input_init(void)
{
    int i;
    if (installed) return;
    for (i = 0; i < 256; i++) { keys[i] = 0; edges[i] = 0; }
    old_isr = getvect(0x09);
    disable();
    setvect(0x09, key_isr);
    enable();
    installed = YES;
}

/* Restaure le gestionnaire du clavier d'origine. */
void input_close(void)
{
    if (!installed) return;
    disable();
    setvect(0x09, old_isr);
    enable();
    installed = NO;
}

bool8 key_down(u8 scancode)     { return keys[scancode & 0x7F]; }
bool8 key_down_ext(u8 scancode) { return keys[128 + (scancode & 0x7F)]; }

/* YES si une touche est enfoncee. */
bool8 key_any(void)
{
    int i;
    for (i = 0; i < 256; i++) if (keys[i]) return YES;
    return NO;
}

/* YES une seule fois par pression de la touche (le front est consomme). */
bool8 key_pressed_edge(u8 scancode)
{
    bool8 e = edges[scancode & 0x7F] | edges[128 + (scancode & 0x7F)];
    edges[scancode & 0x7F] = 0;
    edges[128 + (scancode & 0x7F)] = 0;
    return e;
}

/* Oublie toutes les pressions memorisees : seules les pressions qui suivent comptent. Les touches encore
   maintenues restent maintenues (pas de nouvelle pression tant qu'elles ne sont pas relachees). */
void input_flush(void)
{
    int i;
    disable();
    for (i = 0; i < 256; i++) edges[i] = 0;
    enable();
}

/* YES si la fleche de la direction `d` est maintenue (pave des fleches ou pave numerique). */
static bool8 dir_held(u8 d)
{
    u8 sc = (d == DIR_UP) ? SC_UP : (d == DIR_DOWN) ? SC_DOWN :
            (d == DIR_LEFT) ? SC_LEFT : SC_RIGHT;
    return key_down(sc) || key_down_ext(sc);
}

/* Direction demandee par le joueur : la derniere fleche pressee si elle est encore maintenue, sinon la
   premiere fleche maintenue, sinon DIR_NONE. */
u8 input_dir(void)
{
    u8 d;
    if (last_dir != DIR_NONE && dir_held(last_dir)) return last_dir;
    for (d = 0; d < 4; d++)
        if (dir_held(d)) return d;
    return DIR_NONE;
}
