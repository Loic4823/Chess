# Jeu d'Échecs en C avec SDL2 et IA

Un jeu d'échecs complet développé en C, utilisant la bibliothèque SDL2 pour l'interface graphique. Le projet inclut une intelligence artificielle (IA) capable de jouer contre l'utilisateur, un système de sauvegarde, et une interface graphique soignée.

(Pensez à ajouter ici une capture d'écran de votre jeu en action !)
**Table des matières**

1. À propos du projet
2. Fonctionnalités
3. Démarrage
    - Prérequis
    - Structure des dossiers
    - Compilation
4. Comment jouer
5. Auteurs

### À propos du projet

Ce projet est une implémentation complète d'un jeu d'échecs. Il a été développé en C standard et s'appuie sur les bibliothèques SDL2, SDL2_image et SDL2_ttf pour gérer l'affichage graphique, le rendu des pièces et du texte.

Le moteur de jeu respecte l'ensemble des règles officielles des échecs et propose une expérience de jeu fluide contre un autre joueur ou contre l'ordinateur.
### Fonctionnalités

- Deux modes de jeu : Joueur contre Joueur (JcJ) et Joueur contre IA (JvIA).
- Interface Graphique Complète : Gérée par SDL2, avec un plateau de jeu, des pièces, la mise en surbrillance des cases sélectionnées et du dernier coup joué.
- Moteur d'échecs complet :
    - Gestion de tous les déplacements des pièces.
    - Coups spéciaux implémentés : Roque, prise en passant, promotion des pions.
    - Détection d'échec, d'échec et mat, et de pat.
    - Gestion des nulles par répétition (règle des 3 répétitions) et par la règle des 50 coups.
- Intelligence Artificielle Avancée :
    - Algorithme de recherche Alpha-Bêta avec approfondissement itératif (Iterative Deepening).
    - Tables de transposition basées sur le hachage de Zobrist pour optimiser la recherche.
    - Recherche de Quiescence pour stabiliser l'évaluation dans les positions tactiques.
    - Heuristiques d'ordonnancement des coups : Killer Moves et History Heuristic.
    - Fonction d'évaluation complexe prenant en compte le matériel, la position des pièces (PST), la mobilité, et la sécurité du roi.
    - Routines dédiées pour les finales simples (Roi+Tour vs Roi, Roi+Dame vs Roi).
- Système de Sauvegarde :
    - Plusieurs emplacements de sauvegarde disponibles.
    - Possibilité de sauvegarder, charger, renommer et supprimer une partie.
- Interface Utilisateur Soignée :
    - Menu principal, menus de chargement/sauvegarde.
    - Affichage des règles du jeu directement dans l'application.
    - Panneau latéral affichant les informations de la partie.

### Démarrage

Suivez ces instructions pour compiler et lancer le projet sur votre machine.
**Prérequis**

- Un compilateur C (comme GCC).
- Les bibliothèques de développement SDL2, SDL2_image, et SDL2_ttf.

**Structure des dossiers**

Pour que les scripts de compilation fonctionnent, votre projet doit respecter la structure suivante :

```
MyChessProject/
├── src/
│   ├── assets/
│   ├── main.c
│   └── ... (tous les .c et .h)
├── include/
├── lib/
├── bin/
│   └── Executable
├── Compile_Windows.bat
└── Compile_Linux.sh
```

**Compilation**

Des scripts sont fournis pour Windows et Linux.
**Windows**

1. Assurez-vous d'avoir installé MinGW (pour gcc).
2. Téléchargez les bibliothèques de développement SDL2 pour MinGW et placez les fichiers .h dans include/SDL2/ et les fichiers .a dans lib/.
3. Double-cliquez sur Compile_Windows.bat pour lancer la compilation.

**Contenu de Compile_Windows.bat :**
```bat
@echo off
del bin\ChessGame.exe 2>nul
echo "Debut de la compilation..."
gcc -Wall -Wextra -O2 -Iinclude -Llib ^
    src\main.c ^
    src\chess_logic.c ^
    src\ai.c ^
    src\input.c ^
    src\save_load.c ^
    src\graphics.c ^
    -o bin/ChessGame.exe ^
    -lmingw32 -lSDL2main -lSDL2 -lSDL2_image -lSDL2_ttf -lm -fopenmp
if %errorlevel% neq 0 (
    echo "Erreur lors de la compilation."
) else (
    echo "Compilation terminee avec succes. Executable : bin\ChessGame.exe"
)
pause
```

**Contenu de Compile_Linux.sh :**

```sh
    Installez les dépendances via votre gestionnaire de paquets. Sur Debian/Ubuntu :
    Bash

    sudo apt-get install build-essential libsdl2-dev libsdl2-image-dev libsdl2-ttf-dev

    Rendez le script exécutable : chmod +x Compile_Linux.sh
    Lancez la compilation : ./Compile_Linux.sh

Contenu de Compile_Linux.sh :
Bash

mkdir -p bin
rm -f bin/ChessGame
echo "Début de la compilation..."
gcc -Wall -Wextra -O2 \
    src/main.c src/chess_logic.c src/ai.c src/input.c src/save_load.c src/graphics.c \
    -o bin/ChessGame \
    $(sdl2-config --cflags --libs) -lSDL2_image -lSDL2_ttf -lm -fopenmp
if [ $? -eq 0 ]; then
    echo "Compilation terminée avec succès. Executable : ./bin/ChessGame"
    echo "N'oubliez pas de copier le dossier 'assets' de 'src' vers 'bin' pour lancer le jeu."
else
    echo "Erreur lors de la compilation."
fi
```

**Contenu de Compile_macOS :**

```sh
mkdir -p bin

rm -f bin/ChessGame

echo "Début de la compilation sur macOS..."

gcc -Wall -Wextra -O2 \
    src/main.c \
    src/chess_logic.c \
    src/ai.c \
    src/input.c \
    src/save_load.c \
    src/graphics.c \
    -o bin/ChessGame \
    $(sdl2-config --cflags --libs) -lSDL2_image -lSDL2_ttf -lm -fopenmp

COMPILE_STATUS=$?
if [ $COMPILE_STATUS -eq 0 ]; then
    echo "Compilation terminée avec succès. Exécutable : ./bin/ChessGame"
    echo "N'oubliez pas de copier le dossier 'assets' de 'src' vers 'bin' pour lancer le jeu."
else
    echo "Erreur lors de la compilation (Statut: $COMPILE_STATUS)."
fi

exit $COMPILE_STATUS
```

### Comment jouer

1. Après une compilation réussie, un exécutable sera créé dans le dossier bin/.
2. Lancez ChessGame.exe (Windows) ou exécutez ./bin/ChessGame (Linux).

### Autre :

Si la fenetre n'est pas de la taille que vous souhaitez pour pouvez la modifier dans le fichier /src/constants.h aux lignes: 4 et 10.

Vous pouvez également y modifier différent paramètres.

---

Ce projet a été créé par Loïc PORTOIS, Abel MARQUET et Baptiste GUILBERT.