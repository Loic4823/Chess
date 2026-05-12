mkdir -p bin

rm -f bin/ChessGame

echo "Début de la compilation..."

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
    echo "Compilation terminée avec succès. Executable : ./bin/ChessGame"
    echo "N'oubliez pas de copier le dossier 'assets' de 'src' vers 'bin' pour lancer le jeu."
else
    echo "Erreur lors de la compilation (Statut: $COMPILE_STATUS)."
fi

exit $COMPILE_STATUS