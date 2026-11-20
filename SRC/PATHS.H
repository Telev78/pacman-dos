/* PATHS.H - les fichiers du jeu sont cherches dans le dossier de l'executable, pas dans le dossier courant. */
#ifndef PATHS_H
#define PATHS_H

void paths_init(const char* argv0);          /* a appeler au debut de main() avec argv[0] */
const char* app_path(const char* rel);       /* "X.DAT" -> "C:\\JEU\\X.DAT" (tampon statique, 2 appels valides) */


#include <stdio.h>
/* Ouvre un fichier en lecture avec un gros tampon (16 Ko) : sur disquette, des lectures de 512 octets coutent un
   tour de disque chacune. slot 0 ou 1 = tampon a utiliser (deux fichiers ouverts en meme temps). */
FILE* open_big(const char* rel, unsigned char slot);
void  big_free(void);                        /* libere les tampons une fois tous les chargements termines */

#endif
