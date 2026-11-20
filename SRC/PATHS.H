/* PATHS.H - les fichiers du jeu sont cherches dans le dossier de l'executable, pas dans le dossier courant. */
#ifndef PATHS_H
#define PATHS_H

void paths_init(const char* argv0);          /* a appeler au debut de main() avec argv[0] */
const char* app_path(const char* rel);       /* "X.DAT" -> "C:\\JEU\\X.DAT" (tampon statique, 2 appels valides) */

#endif
