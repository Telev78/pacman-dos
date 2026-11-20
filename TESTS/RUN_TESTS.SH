#!/bin/sh
# Lance les tests de regles sur l'hote (Linux / macOS / WSL : g++ requis).
# Usage, depuis la racine du projet :  sh TESTS/RUN_TESTS.SH
# Les sources DOS sont copiees en minuscules dans un dossier temporaire : rien n'est modifie dans le projet.
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
W=$(mktemp -d)
for f in "$ROOT"/SRC/*; do b=$(basename "$f" | tr 'A-Z' 'a-z'); tr -d '\r' < "$f" > "$W/$b"; done
cp "$ROOT"/TESTS/*.cpp "$W"/
cp "$ROOT"/ASSETS/GRAPHICS/MAZE.TXT "$W"/
cd "$W"
SRCS="ghost.cpp ghosthse.cpp pacman.cpp waves.cpp world.cpp levels.cpp maze.cpp netrand.cpp fruit.cpp"
FAIL=0
for t in tghost thouse t5c tfruit t4b; do
    g++ -fpermissive -w -I. $t.cpp $SRCS -o $t
    echo "== $t"
    if ./$t | tail -1 | grep -q "TOUT OK"; then echo "   OK"; else echo "   ECHEC"; FAIL=1; fi
done
g++ -fpermissive -w -I. tdemo.cpp $SRCS -o tdemo
echo "== tdemo (rejeu de la demo)"; ./tdemo | tail -1
rm -rf "$W"
[ $FAIL = 0 ] && echo "TOUS LES TESTS OK" || { echo "ECHECS"; exit 1; }
