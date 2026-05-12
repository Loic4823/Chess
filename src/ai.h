#ifndef AI_H
#define AI_H

#include <stdbool.h>
#include <SDL2/SDL.h>
#include "types.h"
#include "constants.h"

extern TranspositionEntree tableTT[TAILLE_TABLE_TT];
extern bool stopRecherche;

void initialiserZobrist();
void initialiserAI();
unsigned long long calculerHashZobrist(const EtatEchiquier* etat);
int evaluerPosition(const EtatEchiquier* etat);
int alphaBeta(EtatEchiquier* etat, int profondeur, int ply, int alpha, int beta, bool peutNullMove, bool* tempsEcoule, Uint32 heureDebut);
CoupPossible tourIA(EtatEchiquier* etatActuel);
bool estFinDePartieRoiSeulContrePieces(const EtatEchiquier* etat, int couleurRoiSeul);

#endif