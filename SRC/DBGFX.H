/* DBGFX.H - graphismes de debug generes par le code (aucun asset requis)
 * Sert tant que les vrais assets ne sont pas la : /D ou assets manquants.
 */
#ifndef PM_DBGFX_H
#define PM_DBGFX_H
#include "pmtypes.h"
#include "assets.h"
#include "maze.h"

void dbg_init(void);                             /* police BIOS, sprites, palette */
const u8* dbg_palette(void);                     /* 768 octets, valeurs VGA 6 bits */
void dbg_build_maze_cache(const MazeState* m);
void dbg_erase_tile(int tx, int ty);
void dbg_panel(u16 page);
/* bg = 0xFF : fond transparent */
void dbg_text(u16 page, int x, int y, const char* s, u8 fg, u8 bg);
void dbg_pac_sprite(u8 dir, u8 frame, Sprite* out);
/* kind : 0 normal, 1 vulnerable bleu, 2 vulnerable blanc (clignote), 3 yeux seuls */
void dbg_ghost_sprite(u8 ghost, u8 kind, u8 dir, u8 frame, Sprite* out);

#endif
