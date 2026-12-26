# PAC-MAN DOS

🇫🇷 Français · [🇬🇧 English](README.en.md)

Un clone de Pac-Man pour **MS-DOS**, écrit en C++ pour **Borland C++ 3.1** (modèle Large, 286).
Affichage VGA **Mode X 360×270** (pixels carrés, double page, sans scintillement), son **Sound Blaster**, **AdLib** ou **haut-parleur PC**.

Les règles de jeu suivent [le dossier Pac-Man](https://pacman.holenet.info/) : comportement des fantômes, vagues, maison, fruits, niveaux, intermissions et démo y sont reproduits à l'identique.

Testé sur **286 à 20 MHz** et **486 DX2/66** réels, ainsi que sous DOSBox-X et 86Box. L'ensemble tient sur **une disquette de 360 Ko**.

## Fonctionnalités

- 1 ou 2 joueurs (chaque joueur a son labyrinthe, ses vies et son niveau)
- Les 4 fantômes avec leurs règles d'origine (Blinky/Cruise Elroy, Pinky, Inky, Clyde), noms de la ROM US
- Mode effrayé, fruits, vie bonus à 10 000 points, niveaux 1 à 21+
- Écran titre, écran d'attente, démonstration rejouée à partir de `demo.txt`
- Les 3 intermissions, avec leur musique
- High score sauvegardé (`HISCORE.DAT`)
- Détection automatique du son : Sound Blaster (sons d'origine, DMA 8 bits), AdLib (synthèse FM OPL2, 3 voix), haut-parleur PC
- Sprites et copie du fond en code machine 8086, pour rester fluide sur un 286

## Matériel requis

| | Minimum |
|---|---|
| Processeur | 286 à 20 MHz |
| Vidéo | VGA |
| Mémoire | environ 640 Ko de mémoire conventionnelle (les sons de la Sound Blaster sont chargés en RAM : ~206 Ko) |
| Disque | 360 Ko (disquette) |
| Son | facultatif : Sound Blaster, AdLib ou haut-parleur PC |

## Lancer le jeu

Placer `PACMAN.EXE` et ses fichiers de données **dans le même dossier** (le jeu les cherche à côté de l'exécutable, quel que soit le dossier courant) :

```
PACMAN.EXE
TILES.DAT  PACMAN.DAT  GHOSTS.DAT  BONUS.DAT  FONT.DAT  LIFE.DAT     (obligatoires)
TITLE.DAT  INTER.DAT   LOGO.DAT                                      (optionnels)
*.RAW                                                                (16 sons Sound Blaster, optionnels)
```

Si un fichier `.DAT` obligatoire manque, le jeu s'arrête avec un message d'erreur (le build debug passe alors en graphismes de debug). Sans les `.RAW`, il utilise l'AdLib ou le haut-parleur.

### Touches

| Touche | Action |
|---|---|
| Flèches | Diriger Pac-Man |
| `1` / `2` | Lancer une partie à 1 ou 2 joueurs (depuis le titre, l'attente ou la démo) |
| `Entrée` / `Espace` | Passer l'écran titre |
| `P` | Pause |
| `Échap` | Retour à l'écran d'attente ; quitte depuis l'écran d'attente |

### Options de la ligne de commande

```
PACMAN [/S:sb|adlib|speaker|none] [/?]
```

| Option | Rôle |
|---|---|
| `/S:sb`, `/S:adlib`, `/S:speaker`, `/S:none` | Forcer un pilote audio (par défaut : détection automatique) |
| `/?` | Afficher l'aide et le numéro de version |

Le numéro de version se change dans `SRC\TEXTS.H` (`GAME_VERSION`) ; il apparaît dans l'aide et sur l'écran d'attente.

#### Options du build debug

Ces options, la touche `T` et les journaux de diagnostic n'existent **que dans le build debug** (`make -DDEBUG`) : ils ne sont pas dans l'exécutable de la release, qui reste plus petit.

| Option ou touche | Rôle |
|---|---|
| `/D` | Graphismes de debug (aussi utilisés si des assets manquent) |
| `/T` | Test du mode vidéo (aucun asset requis) |
| `/B` | Micro-benchmark (écrit `BENCH.TXT`) |
| `/SB[:FICHIER.RAW]` | Test de la Sound Blaster (DSP, IRQ, DMA), compte rendu dans `SBTEST.TXT`, puis sortie |
| `T` (en jeu) | Afficher les cibles des fantômes et le profil de la boucle principale |
| `I` (titre ou attente) | Enchaîner les 3 intermissions |
| (automatique) | `GHOSTLOG.TXT` : déplacements anormaux d'un fantôme ; `PROF.TXT` : profil à la sortie |

## Compiler

### Prérequis

* **DOSBox**, ou une variante (DOSBox-X, DOSBox Staging...).
* Le dossier d'installation de **Borland C++ 3.1** (`BORLANDC`), avec ses sous-dossiers :
  ```text
  BORLANDC/
  ├── BIN/
  ├── INCLUDE/
  ├── LIB/
  └── BGI/
  ```
* **LZEXE** (facultatif), dans un dossier `LZEXE` placé à côté de `BORLANDC` : s'il est présent, le build RELEASE s'en sert pour compresser l'exécutable. Il n'est pas utilisé par le build DEBUG.

Ces dossiers sont réunis dans un même dossier, placé **n'importe où** sur votre machine et de préférence dédié à ces outils :

```text
Outils/
├── BORLANDC/
└── LZEXE/        (facultatif)
```

Le réglage utilisateur `borland.path` désigne ce dossier, **qui contient** `BORLANDC` et `LZEXE`, et non `BORLANDC` lui-même (voir ci-dessous).

Pour la compilation, deux lecteurs sont montés dans DOSBox :

| Lecteur | Contenu |
|---|---|
| `C:` | le dossier qui contient `BORLANDC` et `LZEXE` |
| `D:` | le dossier racine du projet |

Les tâches VS Code font ce montage automatiquement, et le compilateur se trouve ainsi dans `C:\BORLANDC`, son emplacement habituel sur un PC sous DOS, attendu par le makefile (`BC_PATH = C:\BORLANDC`). LZEXE, s'il est installé, se trouve dans `C:\LZEXE`.

### Configuration

Les emplacements propres à chaque machine se définissent dans le `settings.json` **utilisateur** de VSCode (`Ctrl+Shift+P` > **Preferences: Open User Settings (JSON)**), et non dans `.vscode/settings.json`, qui serait prioritaire.

Windows :

```json
"dosbox.windows.installPath":  "C:\\Chemin\\Vers\\DOSBox",
"dosbox.windows.executableName": "dosbox.exe",
"borland.path": "C:\\Chemin\\Vers\\Outils"
```

Linux (chemin absolu, sans `~`) :

```json
"dosbox.linux.binaryName": "dosbox",
"borland.path": "/home/<nom>/dev/outils"
```

### Avec VSCode

Les tâches (`.vscode/tasks.json`) montent le projet et les outils dans DOSBox, ajoutent `C:\BORLANDC\BIN` au `PATH` (ainsi que `C:\LZEXE`, sauf pour le build DEBUG, qui n'en a pas besoin), puis lancent `make`.

```
make                 build RELEASE, compressé si LZEXE est présent ; copie aussi les assets dans BUILD\
make -DDEBUG         build DEBUG (options /D /T /B /SB, touches T et I, profil, journaux)
make deploy          copie seulement les assets dans BUILD\
make clean           efface les .OBJ et l'exécutable
```

Les dossiers `OBJ` et `BUILD` doivent exister (la tâche « Préparer l'environnement de build » les crée). L'exécutable est produit dans `BUILD\PACMAN.EXE`.

En RELEASE, le makefile compresse l'exécutable avec **LZEXE** juste après l'édition de liens, à condition de trouver `C:\LZEXE\LZEXE.EXE` (variable `LZEXE` du `MAKEFILE`, à adapter s'il est ailleurs). Sinon, il affiche un message et l'exécutable n'est pas compressé : le jeu fonctionne de la même façon, le fichier est seulement plus gros.

### Avec l'IDE Borland C++ 3.1

Deux projets sont disponibles :

| Dossier | Variante |
|---|---|
| `PROJECT\RELEASE` | version optimisée, identique à celle produite par `make` avant l'éventuelle compression par LZEXE |
| `PROJECT\DEBUG` | version avec informations de débogage, comme `make -DDEBUG` |

La tâche VSCode « Ouvre DOS » ouvre DOSBox avec le compilateur et LZEXE dans le `PATH`. Lancer ensuite `bc`, puis ouvrir le fichier `.PRJ` voulu (**Project > Open project**).

- L'IDE ne compresse pas l'exécutable : lancer LZEXE à la main si besoin, ou utiliser `make`.
- Après un changement de variante, faire **Compile > Build all**.
- Les assets doivent être à côté de l'exécutable (`make deploy`).
- Pour déboguer dans l'IDE, régler **Options > Debugger > Program Heap Size** à 256 Ko : avec 64 Ko, le chargement des graphismes échoue.
- Tout nouveau `.CPP` doit être ajouté à `BUILD_OBJS` dans le `MAKEFILE` **et** dans les deux projets.

Options du compilateur :

- RELEASE : `-ml -2 -O2 -G -Z -d -N-`
- DEBUG : `-ml -2 -Od -N- -v -DDEBUG` (sans optimisation, donc nettement plus lent)

**Toujours `-2`, jamais `-3`** : le code 386 plante sur un 286.

## Organisation du projet

```
SRC\            sources C++ (logique de jeu en classes, rendu, son, pilotes) ; TEXTS.H regroupe tous les textes
ASSETS\GRAPHICS planches PNG (sources), .DAT générés, palette, labyrinthe (MAZE.TXT) ; voir README.TXT
ASSETS\SOUNDS   sons .WAV (sources), .RAW générés pour la Sound Blaster
TOOLS\          scripts de conversion et de génération ; voir LISEZMOI.TXT
TESTS\          tests de la logique de jeu, sur PC hôte ; voir LISEZMOI.TXT
BUILD\          exécutable et assets copiés
OBJ\            fichiers objets
PROJECT\        projets de l'IDE Borland C++ 3.1 (DEBUG et RELEASE)
```

Le labyrinthe logique, la palette et le dessin du labyrinthe sont **intégrés dans l'exécutable** (`MAZEDATA.H`, `PALDATA.H`, `MAZEGFX.H`, générés par `TOOLS\EMBED.PY`). `MAZE.DAT` n'est donc pas livré avec le jeu.

## Modifier les assets

| Je modifie | Je lance | Puis |
|---|---|---|
| un PNG (sprites, police, titre…) | `png2dat.py` | recompiler |
| `MAZE.PNG`, `MAZE.TXT` ou la palette | `png2dat.py`, puis `EMBED.PY` | recompiler |
| les WAV (sons Sound Blaster) | `WAV2PCM.PY` | `make deploy` |
| les WAV (haut-parleur et AdLib) | `WAV2SEQ.PY` | recompiler |
| un texte (écran, console, rapports) | `SRC\TEXTS.H` | recompiler |

Le détail de chaque script est dans `TOOLS\LISEZMOI.TXT`.

## Textes

Tous les textes du jeu sont dans `SRC\TEXTS.H` : écrans, messages de la console, comptes rendus de test, noms des fichiers de données. Ce sont des macros `#define`, donc ils ne coûtent aucun octet de plus dans l'exécutable. L'interface est en anglais. La police du jeu ne contient que les majuscules, les chiffres et quelques signes : un texte affiché à l'écran doit s'y limiter.

## Crédits
 
- **Graphismes** : les sprites sont une libre adaptation de ceux publiés par [SuperJustinBros](https://www.spriters-resource.com/profile/superjustinbros/) sur [The Spriters Resource](https://www.spriters-resource.com/).
- **Sons** : les fichiers sons sont ceux publiés par [InTheGrave](https://sounds.spriters-resource.com/profile/inthegrave/) sur [The Sounds Resource](https://sounds.spriters-resource.com/).

## Mentions légales

PAC-MAN est une marque et une œuvre de Bandai Namco Entertainment. Ce projet est un clone non commercial, sans lien avec Bandai Namco. Le code est publié sous la licence du fichier `LICENSE` ; elle ne couvre pas les marques ni les droits que des tiers pourraient détenir sur les graphismes et les sons.