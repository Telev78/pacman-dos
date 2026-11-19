/* DIRTY.H - rectangles sales par page (restauration du fond depuis le cache VRAM)
 *
 * Chaque page a SA liste : on y note ce qu'on a dessine dessus. Avant de
 * redessiner sur une page, on restaure uniquement ses rectangles (latches).
 * Cela traite correctement le page flipping (la page de travail date de 2 frames).
 * Les rectangles sont en pixels ecran, ecretes a la zone labyrinthe et alignes sur 4 px.
 */
#ifndef PM_DIRTY_H
#define PM_DIRTY_H
#include "pmtypes.h"

#define MAX_DIRTY 24

void dirty_reset(void);                                    /* tout est "sale" : restauration complete */
void dirty_add(u8 page_index, int x, int y, int w, int h);
void dirty_add_both(int x, int y, int w, int h);           /* ex: gomme mangee (cache modifie) */
void dirty_restore(u8 page_index, u16 page_ofs);           /* restaure puis vide la liste */

#endif
