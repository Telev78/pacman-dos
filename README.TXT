PAC-MAN DOS - squelette (Borland C++ 3.1, large model, VGA Mode X 360x270)

COMPILER
  MAKE            (MAKEFILE Borland, ajuster BCDIR)       -> PACMAN.EXE
  BUILD.BAT       (repli sans MAKE)
  Aucun asset requis pour le test :  PACMAN /T
  -> mire, damier (cache + latches), sprites ecretes, page flipping, bip (ESPACE).
  Quitter avec ESC : la frequence d'image mesuree s'affiche ; la reporter dans
  SRC\CONFIG.H (TICK_HZ_X100).

ETAT (phase 1 posee, reste a valider)
  Fait, NON COMPILE avec Borland a ce stade : tout le code ci-dessous.
  A valider en premier : la table CRTC 360x270 de VGA_MODX.CPP (calculee a la main).

ARBORESCENCE SRC\
  TYPES/CONFIG   types et constantes (ecran, VRAM, cadence)
  VGA_MODX       mode X, palette, vsync, page flipping, fill_rect
  BLIT           copie par latches (octets !), sprites transparents ecretes
  TIMER          PIT/INT 08h : sert au son uniquement
  INPUT          INT 09h : etats de touches, prefixe E0, derniere direction
  ASSETS/RENDER  chargement .DAT, cache du labyrinthe, panneau, texte
  MAZE           terrain + gommes (MazeState par joueur)
  LEVELS         tables de difficulte (A VERIFIER), phases, vitesses compensees TICK_HZ
  ENTITIES       Pac-Man / fantomes (coquilles vides)
  GAME           etat de partie 1 ou 2 joueurs, score, vie bonus, high score
  SCENES         titre, jeu, intermission, game over, demo (machine a scenes)
  INTERMIS       cinematiques pilotees par des scripts de donnees (placeholder)
  SOUND          facade audio + pilotes (SND_SPK = PC Speaker ; AdLib / SB a ajouter)
  TEST_X         test de la phase 1

PIEGES BORLAND C++ 3.1 (deja pris en compte)
  - pas de bool, pas de stdint.h (voir TYPES.H)
  - la variable d'un for(int i...) reste visible dans le bloc : declarer en tete de fonction
  - pas de new-style cast, pas de namespace
  - donnees globales < 64 Ko au total : gros tableaux via farmalloc
  - memcpy/_fmemcpy interdits pour les copies par latches
  - ISR compilees avec -N- (pas de test de pile)

AJOUTER UN PILOTE AUDIO (AdLib, Sound Blaster)
  1. creer SND_ADL.CPP / SND_SB.CPP exportant un "const SoundDriver"
  2. le declarer dans SOUND.H et l'ajouter a la table drivers[] de SOUND.CPP
  3. ajouter l'objet au MAKEFILE
  Le jeu n'appelle que sound_play(SFX_xxx) et sound_set_loop(LOOP_xxx).

2 JOUEURS : GameState.p[2] (score, vies, niveau, MazeState propres) ; changement de
  joueur = game_switch_player() puis render_build_maze_cache() (voir SCENES.CPP).
INTERMISSIONS : intermission_after(niveau) (LEVELS) + scripts dans INTERMIS.CPP.
