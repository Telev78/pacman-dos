/* PATHS.CPP - dossier de l'executable (argv[0] contient le chemin complet sous DOS 3.0 et plus). */
#include <string.h>
#include "paths.h"

#define PATH_MAX_LEN 100
static char app_dir[PATH_MAX_LEN];           /* "C:\JEU\" avec le separateur final, ou "" */
static char buf[2][PATH_MAX_LEN + 40];
static unsigned char which = 0;

void paths_init(const char* argv0)
{
    int i, last = -1;
    app_dir[0] = 0;
    if (!argv0) return;
    for (i = 0; argv0[i]; i++)
        if (argv0[i] == '\\' || argv0[i] == '/' || argv0[i] == ':') last = i;
    if (last < 0 || last >= PATH_MAX_LEN - 1) return;      /* pas de chemin (DOS 2) : dossier courant */
    memcpy(app_dir, argv0, last + 1);
    app_dir[last + 1] = 0;
}

const char* app_path(const char* rel)
{
    char* b = buf[which];
    which ^= 1;
    strcpy(b, app_dir);
    strcat(b, rel);
    return b;
}
