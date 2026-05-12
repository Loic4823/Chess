@echo off
rem
del bin\ChessGame.exe 2>nul

echo "Debut de la compilation..."

rem
gcc -Wall -Wextra -O2 -Iinclude -Llib ^
    src\main.c ^
    src\chess_logic.c ^
    src\ai.c ^
    src\input.c ^
    src\save_load.c ^
    src\graphics.c ^
    -o bin/ChessGame.exe ^
    -lmingw32 -lSDL2main -lSDL2 -lSDL2_image -lSDL2_ttf -lm -fopenmp

rem
if %errorlevel% neq 0 (
    echo "Erreur lors de la compilation."
) else (
    echo "Compilation terminee avec succes. Executable : bin\ChessGame.exe"
)

pause