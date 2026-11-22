/* PATHS.CPP - dossier de l'executable (argv[0] contient le chemin complet sous DOS 3.0 et plus). */
#include <stdio.h>
#include <string.h>
#include <alloc.h>
#ifdef __BORLANDC__
#include <dos.h>
#endif
#include "paths.h"

#define PATH_MAX_LEN 100
static char app_dir[PATH_MAX_LEN];           /* "C:\JEU\" avec le separateur final, ou "" */
static char buf[2][PATH_MAX_LEN + 40];
static unsigned char which = 0;

#ifdef __BORLANDC__
/* Gestionnaire d'erreur critique DOS (INT 24h) : disquette protegee en ecriture, lecteur vide, etc.
   Sans lui, DOS affiche "Abort, Retry, Fail?" en mode texte, invisible en mode graphique : le jeu semble gele.
   hardretn(-1) rend la main au programme avec un echec : fopen() renvoie NULL et le jeu continue. */
static int crit_error(int errval, int ax, int bp, int si)
{
    (void)errval; (void)ax; (void)bp; (void)si;
    hardretn(-1);
    return 2;                                /* jamais atteint */
}
#endif

/* Memorise le dossier de l'executable d'apres argv[0] ; sans chemin (DOS 2), le dossier courant sera utilise. */
void paths_init(const char* argv0)
{
    int i, last = -1;
    app_dir[0] = 0;
#ifdef __BORLANDC__
    harderr(crit_error);                     /* une erreur de disque ne doit jamais bloquer le jeu */
#endif
    if (!argv0) return;
    for (i = 0; argv0[i]; i++)
        if (argv0[i] == '\\' || argv0[i] == '/' || argv0[i] == ':') last = i;
    if (last < 0 || last >= PATH_MAX_LEN - 1) return;      /* pas de chemin (DOS 2) : dossier courant */
    memcpy(app_dir, argv0, last + 1);
    app_dir[last + 1] = 0;
}

/* Chemin complet d'un fichier du jeu (dossier de l'executable + nom). Deux tampons alternes : deux appels
   successifs restent valides en meme temps. */
const char* app_path(const char* rel)
{
    char* b = buf[which];
    which ^= 1;
    strcpy(b, app_dir);
    strcat(b, rel);
    return b;
}

#define BIG_BUF 16384U
static char far* big_buf[2];

/* Ouvre un fichier en lecture avec un tampon de 16 Ko (slot 0 ou 1) : sur disquette, les gros blocs evitent
   un tour de disque par lecture de 512 octets. */
FILE* open_big(const char* rel, unsigned char slot)
{
    FILE* f = fopen(app_path(rel), "rb");
    if (!f) return 0;
    if (!big_buf[slot]) big_buf[slot] = (char far*)farmalloc(BIG_BUF);
    if (big_buf[slot]) setvbuf(f, big_buf[slot], _IOFBF, BIG_BUF);
    return f;
}

/* Libere les deux tampons de lecture une fois tous les assets charges. */
void big_free(void)
{
    unsigned char i;
    for (i = 0; i < 2; i++)
        if (big_buf[i]) { farfree(big_buf[i]); big_buf[i] = 0; }
}
