PAC-MAN DOS - GRAPHISMES (ASSETS)
=================================

Ce fichier decrit les planches PNG, la palette, l'ordre des cellules et la
conversion en .DAT.  Les outils sont decrits dans TOOLS\LISEZMOI.TXT.

Au runtime, tous les .DAT (sauf MAZE.DAT) et les .RAW de ASSETS\SOUNDS sont
cherches dans le dossier de l'executable.  MAZE.DAT, MAZE.TXT et PALETTE.PAL ne
sont plus lus par le jeu : ils sont integres au code par TOOLS\EMBED.PY
(SRC\MAZEDATA.H, PALDATA.H, MAZEGFX.H) et ne doivent pas etre livres.


1. REGLES COMMUNES
------------------
- PNG indexe 8 bits, non entrelace, sans canal alpha, sans anti-crenelage,
  sans tramage (GIMP : Image > Mode > Indexe, "Aucun tramage").
- Palette de reference : PALETTE.GPL (14 couleurs).  Les indices 0 a 13
  doivent rester identiques aux COL_* de CONFIG.H.
- Le PNG peut avoir sa palette dans n'importe quel ordre : png2dat.py
  reindexe chaque pixel d'apres sa valeur RGB.  En revanche, toute couleur
  utilisee doit exister dans PALETTE.GPL (sinon erreur, avec la position du
  premier pixel fautif).
- Index 0 = magenta FF00FF = TRANSPARENT (sprites uniquement).
  Dans PALETTE.PAL l'entree 0 est forcee a noir.
- Index 1 = noir OPAQUE.  Un noir a l'interieur d'un sprite (contour, etc.)
  est donc en index 1, jamais en index 0.
- Planches opaques (MAZE, TILES, TITLE ; LOGO a fond noir index 1) : aucun pixel en index 0.
  L'outil le signale.
- Ajouter une couleur : l'ajouter a PALETTE.GPL (indices 14 a 31 reserves au
  jeu, 32 a 255 pour le logo et le panneau) et a CONFIG.H si elle doit
  etre nommee.  Ne jamais changer l'index d'une couleur existante sans
  reconvertir tous les fichiers.


2. PALETTE (PALETTE.GPL)
------------------------
 Index  RVB             Usage
 -----  --------------  ------------------------------------------------
   0    255   0 255     transparent (sprites)
   1      0   0   0     noir opaque (fond du labyrinthe, tuiles)
   2     33  33 255     murs du labyrinthe, fantomes vulnerables, pupilles
   3    255   0   0     Blinky, fraise/cerise/pomme, bouche vulnerable
   4     71 183 174     melon (vert clair)
   5     71 183 255     cloche et cle (bleu clair)
   6    222 151  81     tiges (cerise, orange, pomme)
   7      0 255   0     vert (feuilles, melon)
   8    255 183  81     Clyde, orange
   9      0 255 255     Inky, scores des fantomes
  10    255 183 174     gommes, visage des fantomes vulnerables
  11    255 183 255     Pinky, porte de la maison, scores des fruits
  12    222 222 255     blanc des yeux, fantome vulnerable clignotant
  13    255 255   0     Pac-Man, Galaxian, cloche


3. CONVERSION : png2dat.py
--------------------------
Python 3.6+, aucune dependance.  Dans le dossier ASSETS\GRAPHICS :

    python ..\..\TOOLS\png2dat.py                convertit tous les *.PNG
    python ..\..\TOOLS\png2dat.py MAZE.PNG       un seul fichier
    python ..\..\TOOLS\png2dat.py --verifier     controle sans rien ecrire

Apres une modification de MAZE.PNG / MAZE.TXT / palette : python TOOLS\EMBED.PY
ASSETS\GRAPHICS SRC (depuis la racine du projet), puis recompiler.

Sortie : un .DAT par PNG (a cote du PNG) et PALETTE.PAL (a cote de
PALETTE.GPL).  Code de sortie 1 s'il y a une erreur ; les avertissements
(dimensions inattendues, index 0 dans une planche opaque...) n'arretent pas
la conversion.

Format .DAT (octets, petit-boutiste, a lire avec fread dans un tableau
d'octets, pas dans une structure) :

    offset 0   2 octets   'P' 'M'
    offset 2   2 octets   largeur  (u16)
    offset 4   2 octets   hauteur  (u16)
    offset 6   L*H octets indices de palette, ligne par ligne, du haut
                          vers le bas

Les planches sont lues par blocs (open_big, tampon de 16 Ko) : voir PATHS.CPP.

Format PALETTE.PAL : 768 octets, 256 entrees R,V,B en VGA 6 bits (0..63),
arrondies par (v*63+127)/255.  Entrees non definies = 0.  A envoyer au DAC
tel quel (ports 3C8h / 3C9h).


4. PLANCHES
-----------
Les cellules sont adjacentes, sans marge.  "ligne" et "colonne" partent de 0
en haut a gauche.  Sens (dir) : 0 = droite, 1 = gauche, 2 = haut, 3 = bas
(comme Entity.dir).

MAZE.PNG - 224x248
  Labyrinthe vierge, sans gommes.  Indices utilises : 1 (fond), 2 (murs),
  11 (porte).  Parfaitement symetrique gauche/droite.
  Porte de la maison : x 104..119, y 101..102 (16x2 px, colonnes de tuiles
  13 et 14, ligne de tuiles 12).

TILES.PNG - 24x8 (3 tuiles 8x8, toutes OPAQUES, fond noir index 1)
  0 = case vide (entierement noire : sert a effacer une gomme)
  1 = gomme (carre 2x2 en x 3..4, y 3..4)
  2 = super gomme (disque 8x8)

PACMAN.PNG - 80x64 = 5 colonnes x 4 lignes de cellules 16x16 (20 cellules)
  Ordre de LECTURE : COLONNE PAR COLONNE, de haut en bas.
  Numero de cellule n = colonne*4 + ligne.

   n     colonne,ligne   contenu
   0..3  (0, 0..3)       bouche LARGE : droite, gauche, haut, bas
   4..7  (1, 0..3)       bouche MI-OUVERTE : droite, gauche, haut, bas
   8     (2, 0)          bouche FERMEE (disque), commune aux 4 sens
   9..11 (2, 1..3)       mort, images 1 a 3
  12..15 (3, 0..3)       mort, images 4 a 7
  16..19 (4, 0..3)       mort, images 8 a 11 (la derniere = eclatement)

  Cycle de marche conseille : fermee (8), mi-ouverte (4+dir), large
  (0+dir), mi-ouverte (4+dir).
  L'ordre des 11 images de mort est deduit de la taille decroissante des
  formes : a verifier a l'ecran lors du premier test de l'animation.

GHOSTS.PNG - 128x80 = 8 colonnes x 5 lignes de cellules 16x16 (40 cellules)
  Ligne 0 Blinky (3), ligne 1 Pinky (11), ligne 2 Inky (9), ligne 3 Clyde (8).
  Dans chaque ligne, colonne c = dir*2 + image  (image 0 ou 1, alternee
  pour l'ondulation du bas).  Les yeux sont dessines dans le corps.
  Ligne 4 :
    colonnes 0..1   vulnerable bleu, images 0 et 1
    colonnes 2..3   vulnerable blanc (clignotement de fin), images 0 et 1
    colonnes 4..7   yeux seuls (fantome mange qui rentre), dir 0..3
  Corps 14x14 px (x 1..14, y 1..14), centre entre les pixels 7 et 8.

BONUS.PNG - 128x48 = 8 colonnes x 3 lignes de cellules 16x16
  Ligne 0 : fruits, colonnes 0..7 : cerise, fraise, orange, pomme, melon,
            Galaxian, cloche, cle.
  Ligne 1 : colonnes 0..3  scores 100, 300, 500, 700    (16x16, index 11)
            colonnes 4..5  score 1000   (BLOC 32x16)
            colonnes 6..7  score 3000   (BLOC 32x16)
  Ligne 2 : colonnes 0..3  scores 200, 400, 800, 1600   (16x16, index 9)
            colonnes 4..5  score 2000   (BLOC 32x16)
            colonnes 6..7  score 5000   (BLOC 32x16)
  Correspondance fruit/score : cerise 100, fraise 300, orange 500,
  pomme 700, melon 1000, Galaxian 2000, cloche 3000, cle 5000.

  Les 4 scores a quatre chiffres (1000, 2000, 3000, 5000) font 32x16 : ils
  s'etendent sur deux cellules.  Leur origine de dessin est donc decalee
  de 8 px vers la gauche par rapport a un sprite 16x16 (voir section 5).


5. PLACEMENT DES SPRITES A L'ECRAN
----------------------------------
Les positions des entites sont des pixels du labyrinthe ; le centre d'une
tuile est 8*t+4.  A l'ecran, le labyrinthe est decale de 3 lignes
(y_ecran = y + 3).

- Sprite 16x16 centre sur (x, y) : origine du dessin = (x-8, y-8).
- Bloc de score 32x16 centre sur (x, y) : origine = (x-16, y-8), c'est-a-dire
  8 px plus a gauche que pour un 16x16.
- Sprite 32x16 de INTER.PNG (fantome qui traine sa tunique) : le corps du
  fantome est dans la moitie droite du bloc (x 16..30).  Decalage a regler
  a l'ecran lors de la mise en place de l'intermission.
- Blocs 32x32 de Pac-Man geant : origine = (x-16, y-16).
- Les sprites sont ecretes sur x dans [0, 224) et y dans [3, 251).
- Pac-Man fait 13 px (x 1..13, centre au pixel 7) alors que les fantomes
  font 14 px : avec la regle ci-dessus Pac-Man est decale d'un demi-pixel
  vers la gauche et le haut.  Si c'est visible, utiliser (x-7, y-7) pour
  Pac-Man seulement.

Centrage des 4 blocs de score (BONUS.PNG, mesure) : le texte est presque
centre dans son bloc de 32 px.  2000, 3000 et 5000 (20 px de large, x 7..26
dans le bloc) sont decales de 1 px vers la droite par rapport au centre
exact ; 1000 (18 px, x 9..26) de 2 px.  Avec l'origine (x-16, y-8) c'est
negligeable.  Pour un centrage exact : decaler 1000 de 2 px et les trois
autres de 1 px vers la gauche.


6. AUTRES PLANCHES
------------------
FONT.PNG - 128x32 = 16 colonnes x 4 lignes de cellules 8x8
  Une seule bande, en blanc (index 12).  Les pixels non transparents sont
  remplaces a l'execution par la couleur demandee : leur couleur dans le
  PNG n'a pas d'importance.  Couleurs de texte de l'arcade a utiliser :
  blanc 12, rouge 3, rose 11, cyan 9, orange 8, peche 10, jaune 13.
  Contenu (ligne, colonne ; fond index 0) :
    ligne 0 : A..O  (colonnes 0..14) ; colonne 15 vide
    ligne 1 : P..Z  (colonnes 0..10), '!' (11), copyright (12),
              "PTS" en petits caracteres sur 3 cellules (13..15)
    ligne 2 : 0..9  (colonnes 0..9), '/' (10), '-' (11), guillemet '"' (12),
              '.' (13, pour le numero de version), colonnes 14..15 vides
    ligne 3 : logo "namco" sur 7 cellules (colonnes 0..6), reste vide
  L'ordre n'est PAS l'ordre ASCII : le code utilise une table de
  correspondance caractere -> (ligne, colonne).  Une cellule vide sert
  d'espace.  Le jeu de glyphes couvre tous les caracteres utilises par le
  jeu (verifie par l'auteur).
  Contrainte controlee par l'outil : chaque cellule 8x8 est monochrome
  (fond index 0 + une seule couleur).
  Le panneau lateral (scores, 1UP / 2UP clignotant, HIGH SCORE...) n'a pas
  de PNG : il est construit a l'execution avec cette police.
  Le logo "namco" et le copyright sont des marques de Bandai Namco : sans
  souci pour un usage prive, a retirer ou remplacer en cas de diffusion.

INTER.PNG - 96x80 (intermissions)
  Lignes 0..1 : 3 blocs 32x32 (x 0, 32, 64) : Pac-Man geant, bouche large
                (occupe x 0..23), mi-ouverte (x 0..29), fermee (x 0..31).
                Bouche vers la droite.
  Ligne 2     : 6 cellules 16x16 (cellule 5 vide) : clou (cellule 0, pixels
                blancs au bord droit) et morceaux de tunique rouge de plus
                en plus grands (cellules 1 a 3), puis un dernier morceau
                avec un pixel blanc (cellule 4).  Tous ancres en bas a
                droite de leur cellule.
  Ligne 3     : 4 cellules 16x16 : Blinky (cellules 0,1 : pupilles noires
                index 1, peau pale ; cellules 2,3 : pupilles bleues, tunique
                dechiree en damier).  Corps 14x14 (x 1..14, y 1..14).
  Ligne 4     : 2 sprites de 32x16 (x 0..31 et x 32..63) : le fantome qui
                traine sa tunique.  Le contenu occupe x 9..30 de chaque bloc
                (la tunique a gauche, le corps du fantome dans la moitie
                droite x 16..30).  Le bloc 3 (x 64..95) est vide.
  Aucun sprite ne deborde de son bloc.
  Le positionnement du sprite 32x16 de la ligne 4 sera regle a l'ecran,
  lors de la mise en place de l'intermission.

LIFE.PNG - 16x16
  Icone de vie : Pac-Man vers la gauche, bouche ouverte.  Sprite complet de
  16x16 px, utilise tel quel, sans decoupe (dessine en un bloc de 16x16).

TITLE.PNG - 324x75 (logo de l'ecran titre, affiche au demarrage avant l'attract mode)
  Image opaque : fond noir index 1, aucun index 0.  Le jeu efface l'ecran en noir
  et dessine ce logo en (18, 97) : il est donc centre sur l'ecran 360x270.
  TITLE.DAT fait 24 306 octets ; il est charge en RAM comme une planche de deux cellules
  de 162x75 (un sprite ne depasse pas 255 de large) et dessine en deux moities.
  (L'ancienne version, 360x270 plein ecran, pesait 97 Ko pour le meme rendu.)
  Attention : l'index 2 (bleu) est aussi celui des murs, dont la couleur change pendant
  le clignotement de fin de niveau : la palette est restauree avant d'afficher le titre.

LOGO.PNG - 120x34 (petit logo, colonne de droite avant le high score)
  Fond noir opaque (index 1), texte jaune (index 13) ; le contenu occupe
  x 4..114, y 5..28.  La colonne de droite fait 136 px (360-224) : 120 px
  laisse 8 px de marge de chaque cote.
