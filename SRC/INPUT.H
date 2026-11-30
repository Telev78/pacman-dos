/* INPUT.H - clavier par INT 09h (scancodes bruts, make/break) */
#ifndef INPUT_H
#define INPUT_H
#include "pmtypes.h"

/* Scancodes utiles */
#define SC_ESC    0x01
#define SC_1      0x02
#define SC_2      0x03
#define SC_P      0x19
#define SC_T      0x14
#define SC_G      0x22
#define SC_I      0x17
#define SC_ENTER  0x1C
#define SC_SPACE  0x39
#define SC_UP     0x48    /* fleches : prefixe E0 ; meme code sur le pave numerique sans E0 */
#define SC_LEFT   0x4B
#define SC_RIGHT  0x4D
#define SC_DOWN   0x50

/* installe / retire le gestionnaire du clavier (INT 09h) */
void input_init(void);
void input_close(void);

bool8 key_down(u8 scancode);         /* touche principale ou pave numerique */
bool8 key_down_ext(u8 scancode);     /* touche etendue (E0) */
bool8 key_any(void);                 /* une touche quelconque est enfoncee */
bool8 key_pressed_edge(u8 scancode); /* front montant depuis le dernier appel */
void  input_flush(void);             /* oublie les pressions memorisees (pas l'etat des touches maintenues) */
u8    input_dir(void);               /* DIR_* : derniere direction pressee encore tenue */

#endif
