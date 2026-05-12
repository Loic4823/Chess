#include "ai.h"
#include "chess_logic.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <limits.h>
#include <ctype.h>
#include <SDL2/SDL_timer.h>

TranspositionEntree tableTT[TAILLE_TABLE_TT];
CoupPossible killerMoves[MAX_PLY][2];
Uint32 tempsDebutTour;
bool stopRecherche;

unsigned long long zobristTable[8][8][2][6];
unsigned long long zobristTour;
unsigned long long zobristRoqueBleuPetit;
unsigned long long zobristRoqueBleuGrand;
unsigned long long zobristRoqueRougePetit;
unsigned long long zobristRoqueRougeGrand;
unsigned long long zobristEP[8];

int historyTable[2][6][64];

static int comparerCoups(const void* a, const void* b);
static bool estCapture(const EtatEchiquier* etat, CoupPossible coup);
static int static_exchange_evaluation(const EtatEchiquier *etat, int to_x, int to_y, int from_x, int from_y, int side_making_initial_capture);
static PieceEchec get_smallest_attacker_info(const EtatEchiquier *board, int target_x, int target_y, int attacking_side, int *attacker_x, int *attacker_y);
static void genererCapturesEtPromotionsUniquement(EtatEchiquier* etat, CoupPossible* listeCoups, int* nbCoups, int ply);


const int pstPionMG[8][8] = {
    {  0,   0,   0,   0,   0,   0,   0,   0 }, { 50,  50,  50,  50,  50,  50,  50,  50 },
    { 10,  10,  20,  30,  30,  20,  10,  10 }, {  5,   5,  10,  25,  25,  10,   5,   5 },
    {  0,   0,   0,  20,  20,   0,   0,   0 }, {  5,  -5, -10,   0,   0, -10,  -5,   5 },
    {  5,  10,  10, -20, -20,  10,  10,   5 }, {  0,   0,   0,   0,   0,   0,   0,   0 }
};
const int pstPionEG[8][8] = {
    {  0,   0,   0,   0,   0,   0,   0,   0 }, { 70,  70,  70,  70,  70,  70,  70,  70 },
    { 30,  30,  40,  50,  50,  40,  30,  30 }, { 20,  20,  30,  45,  45,  30,  20,  20 },
    { 10,  10,  10,  30,  30,  10,  10,  10 }, {  8,   0, -10,   0,   0, -10,   0,   8 },
    {  8,  10,  10, -20, -20,  10,  10,   8 }, {  0,   0,   0,   0,   0,   0,   0,   0 }
};

const int pstCavalierMG[8][8] = {
    { -50, -40, -30, -30, -30, -30, -40, -50 }, { -40, -20,   0,   0,   0,   0, -20, -40 },
    { -30,   0,  10,  15,  15,  10,   0, -30 }, { -30,   5,  15,  20,  20,  15,   5, -30 },
    { -30,   0,  15,  20,  20,  15,   0, -30 }, { -30,   5,  10,  15,  15,  10,   5, -30 },
    { -40, -20,   0,   5,   5,   0, -20, -40 }, { -50, -40, -30, -30, -30, -30, -40, -50 }
};
const int pstCavalierEG[8][8] = {
    { -30, -20, -20, -20, -20, -20, -20, -30 }, { -20, -10,   0,   5,   5,   0, -10, -20 },
    { -20,   0,  10,  15,  15,  10,   0, -20 }, { -20,   5,  15,  20,  20,  15,   5, -20 },
    { -20,   0,  15,  20,  20,  15,   0, -20 }, { -20,   5,  10,  15,  15,  10,   5, -20 },
    { -20, -10,   0,   5,   5,   0, -10, -20 }, { -30, -20, -20, -20, -20, -20, -20, -30 }
};

const int pstFouMG[8][8] = {
    { -20, -10, -10, -10, -10, -10, -10, -20 }, { -10,   0,   0,   0,   0,   0,   0, -10 },
    { -10,   0,   5,  10,  10,   5,   0, -10 }, { -10,   5,   5,  10,  10,   5,   5, -10 },
    { -10,   0,  10,  10,  10,  10,   0, -10 }, { -10,  10,  10,  10,  10,  10,  10, -10 },
    { -10,   5,   0,   0,   0,   0,   5, -10 }, { -20, -10, -10, -10, -10, -10, -10, -20 }
};
const int pstFouEG[8][8] = {
    { -10,  -5,  -5,  -5,  -5,  -5,  -5, -10 }, {  -5,   0,   5,   5,   5,   5,   0,  -5 },
    {  -5,   5,  10,  12,  12,  10,   5,  -5 }, {  -5,   5,  12,  15,  15,  12,   5,  -5 },
    {  -5,   5,  12,  15,  15,  12,   5,  -5 }, {  -5,  10,  10,  12,  12,  10,  10,  -5 },
    {  -5,   0,   5,   5,   5,   5,   0,  -5 }, { -10,  -5,  -5,  -5,  -5,  -5,  -5, -10 }
};

const int pstTourMG[8][8] = {
    {   0,   0,   0,   0,   0,   0,   0,   0 }, {   5,  10,  10,  10,  10,  10,  10,   5 },
    {  -5,   0,   0,   0,   0,   0,   0,  -5 }, {  -5,   0,   0,   0,   0,   0,   0,  -5 },
    {  -5,   0,   0,   0,   0,   0,   0,  -5 }, {  -5,   0,   0,   0,   0,   0,   0,  -5 },
    {  -5,   0,   0,   0,   0,   0,   0,  -5 }, {   0,   0,   0,   5,   5,   0,   0,   0 }
};
const int pstTourEG[8][8] = {
    {  0,  5,  5,  5,  5,  5,  5,   0 }, {  5, 10, 10, 10, 10, 10, 10,  5 },
    {  0,  5,  5,  5,  5,  5,  5,   0 }, {  0,  5,  5,  5,  5,  5,  5,   0 },
    {  0,  5,  5,  5,  5,  5,  5,   0 }, {  0,  5,  5,  5,  5,  5,  5,   0 },
    { 10, 15, 15, 15, 15, 15, 15,  10 }, {  0,  5,  5,  5,  5,  5,  5,   0 }
};

const int pstDameMG[8][8] = {
    { -20, -10, -10,  -5,  -5, -10, -10, -20 }, { -10,   0,   0,   0,   0,   0,   0, -10 },
    { -10,   0,   5,   5,   5,   5,   0, -10 }, {  -5,   0,   5,   5,   5,   5,   0,  -5 },
    {   0,   0,   5,   5,   5,   5,   0,  -5 }, { -10,   5,   5,   5,   5,   5,   0, -10 },
    { -10,   0,   5,   0,   0,   0,   0, -10 }, { -20, -10, -10,  -5,  -5, -10, -10, -20 }
};
const int pstDameEG[8][8] = {
    { -10,  -5,  -5,   0,   0,  -5,  -5, -10 }, {  -5,   0,   0,   0,   0,   0,   0,  -5 },
    {  -5,   0,   5,   5,   5,   5,   0,  -5 }, {   0,   0,   5,   5,   5,   5,   0,   0 },
    {   0,   0,   5,   5,   5,   5,   0,   0 }, {  -5,   0,   5,   5,   5,   5,   0,  -5 },
    {  -5,   0,   0,   0,   0,   0,   0,  -5 }, { -10,  -5,  -5,   0,   0,  -5,  -5, -10 }
};

const int pstRoiMilieuDePartie[8][8] = {
    { -30, -40, -40, -50, -50, -40, -40, -30 }, { -30, -40, -40, -50, -50, -40, -40, -30 },
    { -30, -40, -40, -50, -50, -40, -40, -30 }, { -30, -40, -40, -50, -50, -40, -40, -30 },
    { -20, -30, -30, -40, -40, -30, -30, -20 }, { -10, -20, -20, -20, -20, -20, -20, -10 },
    {  20,  20,   0,   0,   0,   0,  20,  20 }, {  20,  30,  10,   0,   0,  10,  30,  20 }
};
const int pstRoiFinDePartie[8][8] = {
    { -50, -40, -30, -20, -20, -30, -40, -50 }, { -30, -20, -10,   0,   0, -10, -20, -30 },
    { -30, -10,  20,  30,  30,  20, -10, -30 }, { -30, -10,  30,  40,  40,  30, -10, -30 },
    { -30, -10,  30,  40,  40,  30, -10, -30 }, { -30, -10,  20,  30,  30,  20, -10, -30 },
    { -30, -30,   0,   0,   0,   0, -30, -30 }, { -50, -30, -30, -30, -30, -30, -30, -50 }
};


static const int PENALITE_PION_ISOLE = -15;
static const int PENALITE_PIONS_DOUBLES = -12;
static const int BONUS_MOBILITE_CAVALIER_FOU = 1;
static const int BONUS_MOBILITE_TOUR_DAME = 1;
static const int BONUS_PION_BOUCLIER = 12;
static const int PENALITE_PION_BOUCLIER_AVANCE = -7;
static const int PENALITE_PION_BOUCLIER_MANQUANT = -18;
static const int PENALITE_COLONNE_OUVERTE_ROI = -12;
static const int TEMPO_BONUS = 8;

static const int SCORE_HISTORY_MOVE_BASE = 40000;
static const int SEE_BONUS_CAPTURE_GAGNANTE = 90000;


static bool estCapture(const EtatEchiquier* etat, CoupPossible coup) {
    if (!estPositionValide(coup.x1, coup.y1) || !estPositionValide(coup.x2, coup.y2)) return false;
    if (etat->echiquier[coup.x2][coup.y2].symbole != ' ') {
        return true;
    }
    if (toupper(etat->echiquier[coup.x1][coup.y1].symbole) == 'P' &&
        coup.x2 == etat->ciblePriseEnPassantX &&
        coup.y2 == etat->ciblePriseEnPassantY) {
        return true;
    }
    return false;
}

static unsigned long long rand64() {
    unsigned long long r = 0;
    for (int i = 0; i < 64; i += 32) {
        r <<= 32;
        r ^= (unsigned long long)rand() << 16 | rand();
    }
    return r;
}

void initialiserZobrist() {
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            for (int c = 0; c < 2; c++) {
                for (int p = 0; p < 6; p++) {
                    zobristTable[i][j][c][p] = rand64();
                }
            }
        }
    }
    zobristTour = rand64();
    zobristRoqueBleuPetit = rand64();
    zobristRoqueBleuGrand = rand64();
    zobristRoqueRougePetit = rand64();
    zobristRoqueRougeGrand = rand64();
    for (int i = 0; i < 8; i++) {
        zobristEP[i] = rand64();
    }
}

void initialiserAI() {
    memset(tableTT, 0, sizeof(tableTT));
    memset(killerMoves, 0, sizeof(killerMoves));
    memset(historyTable, 0, sizeof(historyTable));
}

static int obtenirIndexTexturePieceNonSDL(char symbole) {
     switch (toupper(symbole)) {
        case 'P': return 0;
        case 'C': return 1;
        case 'F': return 2;
        case 'T': return 3;
        case 'D': return 4;
        case 'R': return 5;
        default: return -1;
    }
}

unsigned long long calculerHashZobrist(const EtatEchiquier* etat) {
    unsigned long long hash = 0;
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            PieceEchec p = etat->echiquier[i][j];
            if (p.symbole != ' ') {
                int pieceIndex = obtenirIndexTexturePieceNonSDL(p.symbole);
                if (pieceIndex != -1) {
                    hash ^= zobristTable[i][j][p.couleur][pieceIndex];
                }
            }
        }
    }
    if (etat->tourDeJeu == COULEUR_ROUGE) {
        hash ^= zobristTour;
    }
    if (!etat->roiBleuDeplace && !etat->tourBleueH_Deplacee) hash ^= zobristRoqueBleuPetit;
    if (!etat->roiBleuDeplace && !etat->tourBleueA_Deplacee) hash ^= zobristRoqueBleuGrand;
    if (!etat->roiRougeDeplace && !etat->tourRougeH_Deplacee) hash ^= zobristRoqueRougePetit;
    if (!etat->roiRougeDeplace && !etat->tourRougeA_Deplacee) hash ^= zobristRoqueRougeGrand;
    if (etat->ciblePriseEnPassantY != -1) {
        hash ^= zobristEP[etat->ciblePriseEnPassantY];
    }
    return hash;
}

static int obtenirValeurPST(char symbolePiece, int couleur, int x, int y, float phase) {
    int vraiX = (couleur == COULEUR_BLEU) ? x : 7 - x;
    int vraiY = y;
    int mg_score = 0;
    int eg_score = 0;

    switch (toupper(symbolePiece)) {
        case 'P': mg_score = pstPionMG[vraiX][vraiY]; eg_score = pstPionEG[vraiX][vraiY]; break;
        case 'C': mg_score = pstCavalierMG[vraiX][vraiY]; eg_score = pstCavalierEG[vraiX][vraiY]; break;
        case 'F': mg_score = pstFouMG[vraiX][vraiY]; eg_score = pstFouEG[vraiX][vraiY]; break;
        case 'T': mg_score = pstTourMG[vraiX][vraiY]; eg_score = pstTourEG[vraiX][vraiY]; break;
        case 'D': mg_score = pstDameMG[vraiX][vraiY]; eg_score = pstDameEG[vraiX][vraiY]; break;
        case 'R':
            mg_score = pstRoiMilieuDePartie[vraiX][vraiY];
            eg_score = pstRoiFinDePartie[vraiX][vraiY];
            break;
        default: return 0;
    }
    return (int)((float)mg_score * (1.0f - phase) + (float)eg_score * phase);
}

static bool estFichierOuvertOuSemiOuvert(const EtatEchiquier* etat, int colonne, int couleur) {
    for (int ligne = 0; ligne < 8; ++ligne) {
        PieceEchec p = etat->echiquier[ligne][colonne];
        if (p.symbole == 'P' && p.couleur == couleur) {
            return false;
        }
    }
    return true;
}

static bool trouverCoordonneesPiece(const EtatEchiquier* etat, int couleur, char symbole, int* x, int* y) {
    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            if (etat->echiquier[i][j].couleur == couleur && toupper(etat->echiquier[i][j].symbole) == toupper(symbole)) {
                *x = i;
                *y = j;
                return true;
            }
        }
    }
    return false;
}

static bool trouverCoordonneesRoi(const EtatEchiquier* etat, int couleur, int* x, int* y) {
    return trouverCoordonneesPiece(etat, couleur, 'R', x, y);
}

static int calculerDistanceChebyshev(int x1, int y1, int x2, int y2) {
    return fmax(abs(x1 - x2), abs(y1 - y2));
}

static PieceEchec get_smallest_attacker_info(const EtatEchiquier *board, int target_x, int target_y, int attacking_side, int *attacker_x_out, int *attacker_y_out) {
    PieceEchec smallest_attacker = {' ', COULEUR_VIDE};
    int smallest_value = VALEUR_ROI + 1001;
    *attacker_x_out = -1;
    *attacker_y_out = -1;

    for (int r = 0; r < 8; ++r) {
        for (int c = 0; c < 8; ++c) {
            PieceEchec p = board->echiquier[r][c];
            if (p.couleur == attacking_side && p.symbole != ' ') {
                EtatEchiquier temp_board_for_check = *board;
                temp_board_for_check.tourDeJeu = attacking_side;
                temp_board_for_check.ciblePriseEnPassantX = board->ciblePriseEnPassantX;
                temp_board_for_check.ciblePriseEnPassantY = board->ciblePriseEnPassantY;

                if (estCoupValide(&temp_board_for_check, r, c, target_x, target_y, attacking_side, true)) {
                    int val = obtenirValeurMateriel(p.symbole);
                    if (toupper(p.symbole) == 'R') val = VALEUR_ROI + 1000;

                    if (val < smallest_value) {
                        smallest_value = val;
                        smallest_attacker = p;
                        *attacker_x_out = r;
                        *attacker_y_out = c;
                    }
                }
            }
        }
    }
    return smallest_attacker;
}

static int static_exchange_evaluation(const EtatEchiquier *etat, int to_x, int to_y, int initial_from_x, int initial_from_y, int side_making_initial_capture) {
    int gain[32];
    int d = 0;
    EtatEchiquier temp_etat = *etat;

    PieceEchec current_attacker_piece = temp_etat.echiquier[initial_from_x][initial_from_y];
    PieceEchec victim_piece = temp_etat.echiquier[to_x][to_y];

    if (victim_piece.symbole == ' ') {
         if (toupper(current_attacker_piece.symbole) == 'P' &&
             to_x == temp_etat.ciblePriseEnPassantX && to_y == temp_etat.ciblePriseEnPassantY) {
             gain[d] = VALEUR_PION;
         } else {
             return 0;
         }
    } else {
        gain[d] = obtenirValeurMateriel(victim_piece.symbole);
    }

    temp_etat.echiquier[to_x][to_y] = current_attacker_piece;
    temp_etat.echiquier[initial_from_x][initial_from_y] = (PieceEchec){' ', COULEUR_VIDE};
    if (toupper(current_attacker_piece.symbole) == 'P' && to_x == temp_etat.ciblePriseEnPassantX && to_y == temp_etat.ciblePriseEnPassantY) {
         int ep_pawn_x = (side_making_initial_capture == COULEUR_BLEU) ? to_x + 1 : to_x - 1;
         if(estPositionValide(ep_pawn_x, to_y)) temp_etat.echiquier[ep_pawn_x][to_y] = (PieceEchec){' ', COULEUR_VIDE};
    }

    int current_side_to_move = 1 - side_making_initial_capture;

    while (true) {
        d++;
        int next_attacker_x = -1, next_attacker_y = -1;
        PieceEchec next_attacker_info = get_smallest_attacker_info(&temp_etat, to_x, to_y, current_side_to_move, &next_attacker_x, &next_attacker_y);

        if (next_attacker_info.symbole == ' ') {
            break;
        }

        gain[d] = obtenirValeurMateriel(temp_etat.echiquier[to_x][to_y].symbole);
        if (toupper(temp_etat.echiquier[to_x][to_y].symbole) == 'R' && gain[d] == 0) gain[d] = VALEUR_ROI;


        temp_etat.echiquier[to_x][to_y] = next_attacker_info;
        temp_etat.echiquier[next_attacker_x][next_attacker_y] = (PieceEchec){' ', COULEUR_VIDE};
        current_side_to_move = 1 - current_side_to_move;

        if (d >= 31) break;
    }

    while (--d >= 0) {
        if (d == 0) break;
        gain[d-1] = -( (gain[d] > -gain[d-1]) ? gain[d] : -gain[d-1] );
    }

    return gain[0];
}

static int score_move_with_see_and_history(const EtatEchiquier* etat, CoupPossible coup, int ply) {
    int score = 0;
    if (estCapture(etat, coup)) {
        int see_val = static_exchange_evaluation(etat, coup.x2, coup.y2, coup.x1, coup.y1, etat->echiquier[coup.x1][coup.y1].couleur);
        if (see_val >= 0) {
            score = SEE_BONUS_CAPTURE_GAGNANTE + see_val + (obtenirValeurMateriel(etat->echiquier[coup.x2][coup.y2].symbole) / 10);
        } else {
            score = SCORE_CAPTURE_BONUS + see_val;
        }
    } else if (coup.promotion != ' ') {
        score = SCORE_KILLER_1 + obtenirValeurMateriel(coup.promotion);
    } else {
        if (ply < MAX_PLY) {
             if ((killerMoves[ply][0].x1 == coup.x1 && killerMoves[ply][0].y1 == coup.y1 && killerMoves[ply][0].x2 == coup.x2 && killerMoves[ply][0].y2 == coup.y2 && killerMoves[ply][0].promotion == coup.promotion )) {
                 score = SCORE_KILLER_1;
             } else if ((killerMoves[ply][1].x1 == coup.x1 && killerMoves[ply][1].y1 == coup.y1 && killerMoves[ply][1].x2 == coup.x2 && killerMoves[ply][1].y2 == coup.y2 && killerMoves[ply][1].promotion == coup.promotion)) {
                  score = SCORE_KILLER_2;
             } else {
                 int pieceType = obtenirIndexTexturePieceNonSDL(etat->echiquier[coup.x1][coup.y1].symbole);
                 int toSquareIndex = coup.x2 * 8 + coup.y2;
                 if(pieceType != -1 && toSquareIndex >=0 && toSquareIndex < 64) {
                    score = SCORE_HISTORY_MOVE_BASE + historyTable[etat->echiquier[coup.x1][coup.y1].couleur][pieceType][toSquareIndex];
                 }
             }
        }
    }
    return score;
}

static int comparerCoups(const void* a, const void* b) {
    CoupPossible* coupA = (CoupPossible*)a;
    CoupPossible* coupB = (CoupPossible*)b;
    return coupB->score - coupA->score;
}


static void genererEtTrierCoups(EtatEchiquier* etat, CoupPossible* listeCoups, int* nbCoups, int ply) {
    *nbCoups = 0;
    const int MAX_COUPS_POSSIBLES = 256;
    CoupPossible coupTT = {-1,-1,-1,-1,0,' '};
    bool coupTTTrouveValide = false;

    unsigned long long hashActuel = etat->hash;
    int ttIndex = hashActuel % TAILLE_TABLE_TT;
    TranspositionEntree entree = tableTT[ttIndex];
    if (entree.hash == hashActuel && entree.meilleurCoup.x1 != -1) {
        coupTT = entree.meilleurCoup;
        EtatEchiquier etatTestTT;
        if (appliquerCoupSimulation(&etatTestTT, etat, coupTT.x1, coupTT.y1, coupTT.x2, coupTT.y2, coupTT.promotion)) {
             coupTT.score = SCORE_TT_MOVE;
             listeCoups[(*nbCoups)++] = coupTT;
             coupTTTrouveValide = true;
        }
    }

    for (int x1 = 0; x1 < 8; x1++) {
        for (int y1 = 0; y1 < 8; y1++) {
            if (etat->echiquier[x1][y1].couleur == etat->tourDeJeu) {
                for (int x2 = 0; x2 < 8; x2++) {
                    for (int y2 = 0; y2 < 8; y2++) {
                         EtatEchiquier etatTest;
                         PieceEchec pieceDepart = etat->echiquier[x1][y1];
                         bool estPromotion = (toupper(pieceDepart.symbole) == 'P' && ((etat->tourDeJeu == COULEUR_BLEU && x2 == 0) || (etat->tourDeJeu == COULEUR_ROUGE && x2 == 7)));
                         char promotionDefaut = estPromotion ? 'D' : ' ';

                         if (appliquerCoupSimulation(&etatTest, etat, x1, y1, x2, y2, promotionDefaut)) {
                             if (estPromotion) {
                                 char promotions[] = {'D', 'T', 'F', 'C'};
                                 for (int p_idx = 0; p_idx < 4; ++p_idx) {
                                     CoupPossible coupPromo = {x1, y1, x2, y2, 0, promotions[p_idx]};
                                     if (coupTTTrouveValide && coupPromo.x1 == coupTT.x1 && coupPromo.y1 == coupTT.y1 && coupPromo.x2 == coupTT.x2 && coupPromo.y2 == coupTT.y2 && coupPromo.promotion == coupTT.promotion) continue;
                                     coupPromo.score = score_move_with_see_and_history(etat, coupPromo, ply);
                                     if (*nbCoups < MAX_COUPS_POSSIBLES) listeCoups[(*nbCoups)++] = coupPromo;
                                 }
                             } else {
                                  CoupPossible coupCourant = {x1, y1, x2, y2, 0, ' '};
                                  if (coupTTTrouveValide && coupCourant.x1 == coupTT.x1 && coupCourant.y1 == coupTT.y1 && coupCourant.x2 == coupTT.x2 && coupCourant.y2 == coupTT.y2 && coupCourant.promotion == coupTT.promotion) continue;
                                  coupCourant.score = score_move_with_see_and_history(etat, coupCourant, ply);
                                  if (*nbCoups < MAX_COUPS_POSSIBLES) listeCoups[(*nbCoups)++] = coupCourant;
                             }
                         }
                    }
                }
            }
        }
    }
    qsort(listeCoups, *nbCoups, sizeof(CoupPossible), comparerCoups);
}


static void genererCapturesEtPromotionsUniquement(EtatEchiquier* etat, CoupPossible* listeCoups, int* nbCoups, int ply) {
    *nbCoups = 0;
    const int MAX_COUPS_POSSIBLES = 256;

    for (int x1 = 0; x1 < 8; x1++) {
        for (int y1 = 0; y1 < 8; y1++) {
            if (etat->echiquier[x1][y1].couleur == etat->tourDeJeu) {
                for (int x2 = 0; x2 < 8; x2++) {
                    for (int y2 = 0; y2 < 8; y2++) {
                        PieceEchec pieceDepart = etat->echiquier[x1][y1];
                        bool estPromotion = (toupper(pieceDepart.symbole) == 'P' && ((etat->tourDeJeu == COULEUR_BLEU && x2 == 0) || (etat->tourDeJeu == COULEUR_ROUGE && x2 == 7)));
                        CoupPossible tentativeCoup = {x1, y1, x2, y2, 0, ' '};
                        bool estUneCapture = estCapture(etat, tentativeCoup);

                        if (!estUneCapture && !estPromotion) continue;

                        char promotionTest = estPromotion ? 'D' : ' ';
                        EtatEchiquier etatTest;
                        if (appliquerCoupSimulation(&etatTest, etat, x1, y1, x2, y2, promotionTest)) {
                            if (estPromotion) {
                                char promotions[] = {'D', 'T', 'F', 'C'};
                                for (int p_idx = 0; p_idx < 4; ++p_idx) {
                                    CoupPossible coupPromo = {x1, y1, x2, y2, 0, promotions[p_idx]};
                                    coupPromo.score = score_move_with_see_and_history(etat, coupPromo, ply);
                                    if (*nbCoups < MAX_COUPS_POSSIBLES) listeCoups[(*nbCoups)++] = coupPromo;
                                }
                            } else {
                                tentativeCoup.promotion = ' ';
                                tentativeCoup.score = score_move_with_see_and_history(etat, tentativeCoup, ply);
                                if (*nbCoups < MAX_COUPS_POSSIBLES) listeCoups[(*nbCoups)++] = tentativeCoup;
                            }
                        }
                    }
                }
            }
        }
    }
    qsort(listeCoups, *nbCoups, sizeof(CoupPossible), comparerCoups);
}


bool estFinDePartieRoiSeulContrePieces(const EtatEchiquier* etat, int couleurRoiSeul) {
    int couleurAutre = 1 - couleurRoiSeul;
    if (etat->materiel[couleurRoiSeul] > 0) return false;

    int nbDames = 0;
    int nbTours = 0;
    int nbFous = 0;
    int nbCavals = 0;
    bool roiAutreExiste = false;
    bool pionAutreExiste = false;

    for(int i=0; i<8; ++i) {
        for(int j=0; j<8; ++j) {
            PieceEchec p = etat->echiquier[i][j];
            if (p.couleur == couleurAutre) {
                char s = toupper(p.symbole);
                if (s == 'D') nbDames++;
                else if (s == 'T') nbTours++;
                else if (s == 'F') nbFous++;
                else if (s == 'C') nbCavals++;
                else if (s == 'P') pionAutreExiste = true;
                else if (s == 'R') roiAutreExiste = true;
            } else if (p.couleur == couleurRoiSeul && toupper(p.symbole) != 'R') {
                return false;
            }
        }
    }
    if (!roiAutreExiste || pionAutreExiste) return false;

    if (nbDames >= 1) return true;
    if (nbTours >= 1) return true;
    if (nbFous >= 2) return true;
    if (nbFous >= 1 && nbCavals >= 1) return true;

    return false;
}

static CoupPossible trouverMatRoiTourContreRoi(const EtatEchiquier* etat) {
    int iaCouleur = etat->tourDeJeu;
    int oppCouleur = 1 - iaCouleur;
    int iaKX, iaKY, iaRX, iaRY, oppKX, oppKY;

    if (!trouverCoordonneesRoi(etat, iaCouleur, &iaKX, &iaKY) ||
        !trouverCoordonneesRoi(etat, oppCouleur, &oppKX, &oppKY) ||
        !trouverCoordonneesPiece(etat, iaCouleur, 'T', &iaRX, &iaRY)) {
        return (CoupPossible){-1,-1,-1,-1,0,' '};
    }

    CoupPossible coupsLegaux[256];
    int nbCoups;
    genererEtTrierCoups((EtatEchiquier*)etat, coupsLegaux, &nbCoups, 0);

    CoupPossible meilleurCoup = {-1,-1,-1,-1,-SCORE_INFINI * 2,' '};
    int meilleurScore = -SCORE_INFINI * 2;
    CoupPossible coupNonPat = {-1,-1,-1,-1,0,' '};
    bool coupValideExisteNonPat = false;

    for (int i = 0; i < nbCoups; ++i) {
        CoupPossible coup = coupsLegaux[i];
        EtatEchiquier etatSuivant;
        if (!appliquerCoupSimulation(&etatSuivant, etat, coup.x1, coup.y1, coup.x2, coup.y2, coup.promotion)) {
            continue;
        }

        bool estMat = !joueurPeutJouer(&etatSuivant) && estEnEchec(&etatSuivant, oppCouleur);
        bool estPat = !joueurPeutJouer(&etatSuivant) && !estEnEchec(&etatSuivant, oppCouleur);

        if (estMat) {
            coup.score = SCORE_MAT;
            return coup;
        }
        if (estPat) {
            continue;
        }
        coupValideExisteNonPat = true;
        if (coupNonPat.x1 == -1) coupNonPat = coup;

        int score = 0;
        int oppKX_s=0, oppKY_s=0, iaKX_s=0, iaKY_s=0, iaRX_s=0, iaRY_s=0;
        trouverCoordonneesRoi(&etatSuivant, oppCouleur, &oppKX_s, &oppKY_s);
        trouverCoordonneesRoi(&etatSuivant, iaCouleur, &iaKX_s, &iaKY_s);
        trouverCoordonneesPiece(&etatSuivant, iaCouleur, 'T', &iaRX_s, &iaRY_s);

        int distRois_s = calculerDistanceChebyshev(iaKX_s, iaKY_s, oppKX_s, oppKY_s);
        int distRois_avant = calculerDistanceChebyshev(iaKX, iaKY, oppKX, oppKY);

        int boxWidth_s = abs(oppKX_s - iaRX_s) > 1 ? fmax(oppKX_s, 7 - oppKX_s) + 1 : 8;
        int boxHeight_s = abs(oppKY_s - iaRY_s) > 1 ? fmax(oppKY_s, 7 - oppKY_s) + 1 : 8;
        int boxTaille_s = boxWidth_s * boxHeight_s;

        int boxWidth_avant = abs(oppKX - iaRX) > 1 ? fmax(oppKX, 7 - oppKX) + 1 : 8;
        int boxHeight_avant = abs(oppKY - iaRY) > 1 ? fmax(oppKY, 7 - oppKY) + 1 : 8;
        int boxTaille_avant = boxWidth_avant * boxHeight_avant;

        if (toupper(etat->echiquier[coup.x1][coup.y1].symbole) == 'T') {
            if (boxTaille_s < boxTaille_avant && distRois_s > 1) {
                 score += 1000;
            } else if (distRois_avant <= 2) {
                 score -= 50;
            } else {
                 score -= 20;
            }
             if (calculerDistanceChebyshev(iaRX_s, iaRY_s, oppKX_s, oppKY_s) <= 1) {
                 score -= 200;
             }
        } else if (toupper(etat->echiquier[coup.x1][coup.y1].symbole) == 'R') {
             bool estOpposition = (distRois_s >= 2) && ((iaKX_s == oppKX_s) || (iaKY_s == oppKY_s));
             if (distRois_s < distRois_avant && !estOpposition) {
                 score += 800;
             } else if (distRois_s < distRois_avant && estOpposition) {
                  score += 850;
             } else if (estOpposition){
                  score += 100;
             }
             if (distRois_s <= 1) {
                  score -= 1000;
             }
        }
        score += (7 - fmin(oppKX_s, 7 - oppKX_s)) * 15;
        score += (7 - fmin(oppKY_s, 7 - oppKY_s)) * 15;

        if (score > meilleurScore) {
            meilleurScore = score;
            meilleurCoup = coup;
            meilleurCoup.score = score;
        }
    }
    if (meilleurCoup.x1 != -1) return meilleurCoup;
    else if (coupValideExisteNonPat) return coupNonPat;
    if (nbCoups > 0) return coupsLegaux[0];
    return (CoupPossible){-1,-1,-1,-1,0,' '};
}

static CoupPossible trouverMatRoiDameContreRoi(const EtatEchiquier* etat) {
    int iaCouleur = etat->tourDeJeu;
    int oppCouleur = 1 - iaCouleur;
    int iaKX, iaKY, iaQX, iaQY, oppKX, oppKY;

    if (!trouverCoordonneesRoi(etat, iaCouleur, &iaKX, &iaKY) ||
        !trouverCoordonneesRoi(etat, oppCouleur, &oppKX, &oppKY) ||
        !trouverCoordonneesPiece(etat, iaCouleur, 'D', &iaQX, &iaQY)) {
        return (CoupPossible){-1,-1,-1,-1,0,' '};
    }
    CoupPossible coupsLegaux[256];
    int nbCoups;
    genererEtTrierCoups((EtatEchiquier*)etat, coupsLegaux, &nbCoups, 0);
    CoupPossible meilleurCoup = {-1,-1,-1,-1,-SCORE_INFINI*2,' '};
    int meilleurScore = -SCORE_INFINI*2;
    CoupPossible coupNonPat = {-1,-1,-1,-1,0,' '};
    bool coupValideExisteNonPat = false;

    for (int i = 0; i < nbCoups; ++i) {
        CoupPossible coup = coupsLegaux[i];
        EtatEchiquier etatSuivant;
        if (!appliquerCoupSimulation(&etatSuivant, etat, coup.x1, coup.y1, coup.x2, coup.y2, coup.promotion)) {
            continue;
        }
        bool estMat = !joueurPeutJouer(&etatSuivant) && estEnEchec(&etatSuivant, oppCouleur);
        bool estPat = !joueurPeutJouer(&etatSuivant) && !estEnEchec(&etatSuivant, oppCouleur);

        if (estMat) {
            coup.score = SCORE_MAT;
            return coup;
        }
        if (estPat) continue;
        coupValideExisteNonPat = true;
        if (coupNonPat.x1 == -1) coupNonPat = coup;

        int score = 0;
        int oppKX_s=0, oppKY_s=0, iaKX_s=0, iaKY_s=0, iaQX_s=0, iaQY_s=0;
        trouverCoordonneesRoi(&etatSuivant, oppCouleur, &oppKX_s, &oppKY_s);
        trouverCoordonneesRoi(&etatSuivant, iaCouleur, &iaKX_s, &iaKY_s);
        trouverCoordonneesPiece(&etatSuivant, iaCouleur, 'D', &iaQX_s, &iaQY_s);

        int distRois_s = calculerDistanceChebyshev(iaKX_s, iaKY_s, oppKX_s, oppKY_s);
        int distRois_avant = calculerDistanceChebyshev(iaKX, iaKY, oppKX, oppKY);
        int distQk_s_x = abs(iaQX_s - oppKX_s);
        int distQk_s_y = abs(iaQY_s - oppKY_s);
        bool estSautCavalier_s = (distQk_s_x == 1 && distQk_s_y == 2) || (distQk_s_x == 2 && distQk_s_y == 1);
        int distQk_cheb_s = calculerDistanceChebyshev(iaQX_s, iaQY_s, oppKX_s, oppKY_s);

        if (toupper(etat->echiquier[coup.x1][coup.y1].symbole) == 'D') {
            if (estSautCavalier_s) score += 1000;
            else score += 500;
            if (distQk_cheb_s <= 1) score -= 600;
            score += (abs(oppKX_s - 3) + abs(oppKY_s - 3)) * 20;
        } else if (toupper(etat->echiquier[coup.x1][coup.y1].symbole) == 'R') {
             if (oppKX_s == 0 || oppKX_s == 7 || oppKY_s == 0 || oppKY_s == 7) {
                  if (distRois_s < distRois_avant) score += 900;
                  else score += 100;
             } else if (distRois_s < distRois_avant) {
                  score += 200;
             }
            if (distRois_s <= 1) score -= 1000;
        }
        score += (abs(oppKX_s - 3)*2 + abs(oppKY_s - 3)*2) * 10;
        if (score > meilleurScore) {
            meilleurScore = score;
            meilleurCoup = coup;
            meilleurCoup.score = score;
        }
    }
    if (meilleurCoup.x1 != -1) return meilleurCoup;
    else if (coupValideExisteNonPat) return coupNonPat;
    if (nbCoups > 0) return coupsLegaux[0];
    return (CoupPossible){-1,-1,-1,-1,0,' '};
}

static int calculerScoreSecuriteRoi(const EtatEchiquier* etat, int couleurRoi) {
    int scoreSecurite = 0;
    int roiX, roiY;
    if (!trouverCoordonneesRoi(etat, couleurRoi, &roiX, &roiY)) return 0;

    int couleurAdv = 1 - couleurRoi;
    for (int dx = -1; dx <= 1; ++dx) {
        for (int dy = -1; dy <= 1; ++dy) {
            if (dx == 0 && dy == 0) continue;
            int caseX = roiX + dx;
            int caseY = roiY + dy;
            if (estPositionValide(caseX, caseY) && estCaseAttaquee(etat, caseX, caseY, couleurAdv)) {
                scoreSecurite -= PENALITE_SECURITE_ROI;
            }
        }
    }

    bool aRoque = false;
    if (couleurRoi == COULEUR_BLEU) {
        aRoque = etat->roiBleuDeplace && ((roiX == 7 && (roiY == 2 || roiY == 6)) || (!etat->tourBleueA_Deplacee && !etat->tourBleueH_Deplacee && (roiY==2 || roiY==6)));
    } else {
        aRoque = etat->roiRougeDeplace && ((roiX == 0 && (roiY == 2 || roiY == 6)) || (!etat->tourRougeA_Deplacee && !etat->tourRougeH_Deplacee && (roiY==2 || roiY==6)));
    }
     bool estZoneRoqueOuProche = aRoque ||
                        ( (couleurRoi == COULEUR_BLEU && roiX >= 6 && (roiY<=2 || roiY>=5) ) ||
                          (couleurRoi == COULEUR_ROUGE && roiX <= 1 && (roiY<=2 || roiY>=5)) );


    if(estZoneRoqueOuProche) {
        int rangAvantRoi = (couleurRoi == COULEUR_BLEU) ? roiX - 1 : roiX + 1;
        int rangOriginePion = (couleurRoi == COULEUR_BLEU) ? 6 : 1;

        for (int dy_bouclier = -1; dy_bouclier <= 1; ++dy_bouclier) {
            int colPionBouclier = roiY + dy_bouclier;
            if (colPionBouclier < 0 || colPionBouclier > 7) continue;
            if (!estPositionValide(rangAvantRoi, colPionBouclier)) continue;


            PieceEchec pBouclier = etat->echiquier[rangAvantRoi][colPionBouclier];
            if (pBouclier.symbole == 'P' && pBouclier.couleur == couleurRoi) {
                scoreSecurite += BONUS_PION_BOUCLIER;
                if ( (couleurRoi == COULEUR_BLEU && rangAvantRoi < rangOriginePion) ||
                     (couleurRoi == COULEUR_ROUGE && rangAvantRoi > rangOriginePion) ) {
                     scoreSecurite += PENALITE_PION_BOUCLIER_AVANCE;
                }
            } else {
                scoreSecurite += PENALITE_PION_BOUCLIER_MANQUANT;
            }
        }
    }
     for (int colOffset = -1; colOffset <= 1; ++colOffset) {
        int colVerif = roiY + colOffset;
        if (colVerif < 0 || colVerif > 7) continue;

        bool colonneOuvertePourRoi = true;
        for (int r = 0; r < 8; ++r) {
            if (etat->echiquier[r][colVerif].symbole == 'P') {
                colonneOuvertePourRoi = false;
                break;
            }
        }
        if (colonneOuvertePourRoi) {
            bool tourAdverseControle = false;
            for(int r=0; r<8; ++r) {
                PieceEchec pTour = etat->echiquier[r][colVerif];
                if( (toupper(pTour.symbole) == 'T' || toupper(pTour.symbole) == 'D') && pTour.couleur == couleurAdv) {
                    tourAdverseControle = true; break;
                }
            }
            if(tourAdverseControle) scoreSecurite += PENALITE_COLONNE_OUVERTE_ROI;
        }
    }
    return scoreSecurite;
}

static int calculerMobilitePourPiece(const EtatEchiquier* etat, int x, int y, char symbolePiece, int couleurPiece) {
    int mobilite = 0;
    char pieceUpper = toupper(symbolePiece);

    if (pieceUpper == 'C') {
        int dxC[] = {-2, -2, -1, -1, 1, 1, 2, 2};
        int dyC[] = {-1, 1, -2, 2, -2, 2, -1, 1};
        for(int k=0; k<8; ++k){
            int nx = x + dxC[k];
            int ny = y + dyC[k];
            if(estPositionValide(nx,ny) && (etat->echiquier[nx][ny].symbole == ' ' || etat->echiquier[nx][ny].couleur != couleurPiece)) {
                mobilite++;
            }
        }
        return mobilite * BONUS_MOBILITE_CAVALIER_FOU;
    }

    int dxPatterns[8], dyPatterns[8];
    int numPatterns = 0;
    int bonusParCase = BONUS_MOBILITE_TOUR_DAME;

    switch (pieceUpper) {
        case 'F':
            numPatterns = 4;
            dxPatterns[0]=1; dyPatterns[0]=1; dxPatterns[1]=1; dyPatterns[1]=-1;
            dxPatterns[2]=-1; dyPatterns[2]=1; dxPatterns[3]=-1; dyPatterns[3]=-1;
            bonusParCase = BONUS_MOBILITE_CAVALIER_FOU;
            break;
        case 'T':
            numPatterns = 4;
            dxPatterns[0]=1; dyPatterns[0]=0; dxPatterns[1]=-1; dyPatterns[1]=0;
            dxPatterns[2]=0; dyPatterns[2]=1; dxPatterns[3]=0; dyPatterns[3]=-1;
            break;
        case 'D':
            numPatterns = 8;
            dxPatterns[0]=1; dyPatterns[0]=1; dxPatterns[1]=1; dyPatterns[1]=-1;
            dxPatterns[2]=-1; dyPatterns[2]=1; dxPatterns[3]=-1; dyPatterns[3]=-1;
            dxPatterns[4]=1; dyPatterns[4]=0; dxPatterns[5]=-1; dyPatterns[5]=0;
            dxPatterns[6]=0; dyPatterns[6]=1; dxPatterns[7]=0; dyPatterns[7]=-1;
            break;
        default: return 0;
    }

    for (int i = 0; i < numPatterns; ++i) {
        for (int j = 1; j < 8; ++j) {
            int curX = x + dxPatterns[i] * j;
            int curY = y + dyPatterns[i] * j;
            if (!estPositionValide(curX, curY)) break;
            if (etat->echiquier[curX][curY].symbole == ' ') {
                mobilite++;
            } else {
                if (etat->echiquier[curX][curY].couleur != couleurPiece) mobilite++;
                break;
            }
        }
    }
    return mobilite * bonusParCase;
}


int evaluerPosition(const EtatEchiquier* etat) {
    int score = 0;
    int roiBleuX = -1, roiBleuY = -1;
    int roiRougeX = -1, roiRougeY = -1;

    trouverCoordonneesRoi(etat, COULEUR_BLEU, &roiBleuX, &roiBleuY);
    trouverCoordonneesRoi(etat, COULEUR_ROUGE, &roiRougeX, &roiRougeY);

    int matRouge = etat->materiel[COULEUR_ROUGE];
    int matBleu = etat->materiel[COULEUR_BLEU];
    score = matRouge - matBleu;

    int materielTotalInitial = VALEUR_TOUR*4 + VALEUR_CAVALIER*4 + VALEUR_FOU*4 + VALEUR_DAME*2 + VALEUR_PION*16;
    int materielActuelTotal = etat->materiel[COULEUR_BLEU] + etat->materiel[COULEUR_ROUGE];
    float phase = 0.0f;
    if (materielTotalInitial > 0) {
        phase = (float)(materielTotalInitial - materielActuelTotal) / (float)materielTotalInitial;
        if (phase < 0.0f) phase = 0.0f;
        if (phase > 1.0f) phase = 1.0f;
    }

    int pionsParColonne[2][8] = {{0}};

    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            PieceEchec p = etat->echiquier[i][j];
            if (p.symbole == ' ') continue;

            int facteurCouleur = (p.couleur == COULEUR_ROUGE) ? 1 : -1;
            char symboleUpper = toupper(p.symbole);

            if (symboleUpper != 'R') {
                 score += facteurCouleur * obtenirValeurPST(p.symbole, p.couleur, i, j, phase);
            }
            score += facteurCouleur * calculerMobilitePourPiece(etat, i, j, p.symbole, p.couleur);

            if (symboleUpper == 'P') {
                pionsParColonne[p.couleur][j]++;
                bool estPasse = true;
                int direction = (p.couleur == COULEUR_BLEU) ? -1 : 1;
                int rangActuel = (p.couleur == COULEUR_BLEU) ? (7 - i) : i;
                for (int colOffset = -1; colOffset <= 1; ++colOffset) {
                    int checkY = j + colOffset;
                    if (!estPositionValide(i, checkY)) continue;
                    for (int k = i + direction; estPositionValide(k, checkY) ; k += direction) {
                        if (etat->echiquier[k][checkY].symbole == 'P' && etat->echiquier[k][checkY].couleur != p.couleur) {
                            estPasse = false; break;
                        }
                    }
                    if (!estPasse) break;
                }
                if (estPasse) {
                    score += facteurCouleur * (BONUS_PION_PASSE_BASE + rangActuel * rangActuel * (1 + (int)(phase * 2)) );
                }
            } else if (symboleUpper == 'T') {
                if (estFichierOuvertOuSemiOuvert(etat, j, p.couleur)) {
                    bool ennemiPionPresent = false;
                    for(int k=0; k<8; ++k) {
                        if(etat->echiquier[k][j].symbole == 'P' && etat->echiquier[k][j].couleur != p.couleur) {
                            ennemiPionPresent = true; break;
                        }
                    }
                    if (ennemiPionPresent) score += facteurCouleur * BONUS_TOUR_COLONNE_SEMI_OUVERTE;
                    else score += facteurCouleur * BONUS_TOUR_COLONNE_OUVERTE;
                }
            }
        }
    }

    for (int couleur = 0; couleur < 2; ++couleur) {
        int facteurCouleurEval = (couleur == COULEUR_ROUGE) ? 1 : -1;
        for (int j = 0; j < 8; ++j) {
            if (pionsParColonne[couleur][j] > 1) {
                score += facteurCouleurEval * PENALITE_PIONS_DOUBLES * (pionsParColonne[couleur][j] - 1);
            }
            bool pionAmiPresentSurColonne = pionsParColonne[couleur][j] > 0;
            bool pionAmiColonneGauche = (j > 0 && pionsParColonne[couleur][j-1] > 0);
            bool pionAmiColonneDroite = (j < 7 && pionsParColonne[couleur][j+1] > 0);

            if (pionAmiPresentSurColonne && !pionAmiColonneGauche && !pionAmiColonneDroite) {
                 score += facteurCouleurEval * PENALITE_PION_ISOLE;
            }
        }
    }

    if (etat->nbFous[COULEUR_BLEU] >= 2) score -= BONUS_PAIRE_FOUS;
    if (etat->nbFous[COULEUR_ROUGE] >= 2) score += BONUS_PAIRE_FOUS;

    if (roiBleuX != -1) score += obtenirValeurPST('R', COULEUR_BLEU, roiBleuX, roiBleuY, phase) * (-1);
    if (roiRougeX != -1) score += obtenirValeurPST('R', COULEUR_ROUGE, roiRougeX, roiRougeY, phase) * (1);

    float coeffSecuriteRoi = 1.0f - phase;
    score += (int)((float)calculerScoreSecuriteRoi(etat, COULEUR_ROUGE) * coeffSecuriteRoi);
    score -= (int)((float)calculerScoreSecuriteRoi(etat, COULEUR_BLEU) * coeffSecuriteRoi);

    if (phase > 0.5) {
        if (roiBleuX != -1 && roiRougeX != -1) {
            int distRois = abs(roiRougeX - roiBleuX) + abs(roiRougeY - roiBleuY);
            if (matRouge > matBleu + VALEUR_PION * 1.5) {
                score += (14 - distRois) * BONUS_RAPPROCHER_ROI_FINALE;
                score += (fabs((double)roiBleuX - 3.5) + fabs((double)roiBleuY - 3.5)) * BONUS_POUSSER_ROI_VERS_BORD_FINALE;
            } else if (matBleu > matRouge + VALEUR_PION * 1.5) {
                score -= (14 - distRois) * BONUS_RAPPROCHER_ROI_FINALE;
                score -= (fabs((double)roiRougeX - 3.5) + fabs((double)roiRougeY - 3.5)) * BONUS_POUSSER_ROI_VERS_BORD_FINALE;
            }
        }
    }

    int perspective = (etat->tourDeJeu == COULEUR_ROUGE) ? 1 : -1;
    score += perspective * TEMPO_BONUS;

    return score * perspective;
}

static int rechercheQuiescence(EtatEchiquier* etat, int ply, int alpha, int beta) {
    if (stopRecherche) return 0;

    unsigned long long hashActuel = etat->hash;
    int ttIndex = hashActuel % TAILLE_TABLE_TT;
    TranspositionEntree entree = tableTT[ttIndex];

    if (entree.hash == hashActuel && entree.profondeur >= 0) {
        int scoreTT = entree.score;
        if (abs(scoreTT) > SCORE_MAT - MAX_PLY) {
            scoreTT = (scoreTT > 0) ? (scoreTT - ply) : (scoreTT + ply);
        }
        if (entree.type == TT_EXACT) return scoreTT;
        if (entree.type == TT_LOWERBOUND && scoreTT >= beta) return beta;
        if (entree.type == TT_UPPERBOUND && scoreTT <= alpha) return alpha;
    }

    int scoreStatique = evaluerPosition(etat);
    if (ply >= MAX_PLY) return scoreStatique;

    if (scoreStatique >= beta) {
        if (entree.hash != hashActuel || entree.profondeur < 0) {
             tableTT[ttIndex] = (TranspositionEntree){hashActuel, beta, 0, TT_LOWERBOUND, {-1,-1,-1,-1,0,' '}};
        }
        return beta;
    }
    if (scoreStatique > alpha) {
        alpha = scoreStatique;
    }

    CoupPossible coupsTactiques[128];
    int nbCoupsTactiques = 0;
    genererCapturesEtPromotionsUniquement(etat, coupsTactiques, &nbCoupsTactiques, ply);

    if (nbCoupsTactiques == 0) {
        if (estEnEchec(etat, etat->tourDeJeu)) {
             CoupPossible coupsDefense[256]; int nbDefense; genererEtTrierCoups(etat, coupsDefense, &nbDefense, ply);
             if(nbDefense == 0) return (-SCORE_MAT + ply);
        }
        return scoreStatique;
    }

    char typeTT = TT_UPPERBOUND;
    CoupPossible meilleurCoupLocal = {-1,-1,-1,-1,0,' '};

    for (int i = 0; i < nbCoupsTactiques; i++) {
        CoupPossible coupActuel = coupsTactiques[i];

        if (estCapture(etat, coupActuel) && coupActuel.promotion == ' ') {
            int see_score = static_exchange_evaluation(etat, coupActuel.x2, coupActuel.y2, coupActuel.x1, coupActuel.y1, etat->tourDeJeu);
            if (scoreStatique + see_score + VALEUR_PION / 2 < alpha ) {
                continue;
            }
            if (see_score < 0 ) {
                 continue;
            }
        }

        EtatEchiquier etatSuivant;
        if (!appliquerCoupSimulation(&etatSuivant, etat, coupActuel.x1, coupActuel.y1, coupActuel.x2, coupActuel.y2, coupActuel.promotion)) {
             continue;
        }
        int score = -rechercheQuiescence(&etatSuivant, ply + 1, -beta, -alpha);

        if (stopRecherche) return 0;

        if (score >= beta) {
            tableTT[ttIndex] = (TranspositionEntree){hashActuel, beta, 0, TT_LOWERBOUND, coupActuel};
            return beta;
        }
        if (score > alpha) {
            alpha = score;
            typeTT = TT_EXACT;
            meilleurCoupLocal = coupActuel;
        }
    }
    if(meilleurCoupLocal.x1 != -1 || typeTT != TT_UPPERBOUND) {
        tableTT[ttIndex] = (TranspositionEntree){hashActuel, alpha, 0, typeTT, meilleurCoupLocal};
    }
    return alpha;
}

static void enregistrerKillerMove(CoupPossible coup, int ply) {
    if (ply >= MAX_PLY) return;
    if (! (killerMoves[ply][0].x1 == coup.x1 && killerMoves[ply][0].y1 == coup.y1 &&
           killerMoves[ply][0].x2 == coup.x2 && killerMoves[ply][0].y2 == coup.y2 &&
           killerMoves[ply][0].promotion == coup.promotion) )
    {
        killerMoves[ply][1] = killerMoves[ply][0];
        killerMoves[ply][0] = coup;
    }
}

void updateHistoryTable(int couleur, int pieceType, int toSquare, int depth) {
    if (pieceType != -1 && toSquare >= 0 && toSquare < 64) {
        historyTable[couleur][pieceType][toSquare] += depth * depth;
        if (historyTable[couleur][pieceType][toSquare] > 1000000) {
            for(int p=0; p<6; ++p) for(int sq=0; sq<64; ++sq) historyTable[couleur][p][sq] /= 2;
        }
    }
}

int alphaBeta(EtatEchiquier* etat, int profondeur, int ply, int alpha, int beta, bool peutNullMove, bool* tempsEcoule, Uint32 heureDebut) {
    if ((ply > 0) && (SDL_GetTicks() - heureDebut >= TEMPS_MAX_REFLEXION_MS)) {
        stopRecherche = true;
        *tempsEcoule = true;
        return 0;
    }
    if (stopRecherche) return 0;

    if (profondeur <= 0) {
        return rechercheQuiescence(etat, ply, alpha, beta);
    }

    unsigned long long hashActuel = etat->hash;
    int ttIndex = hashActuel % TAILLE_TABLE_TT;
    TranspositionEntree entree = tableTT[ttIndex];

    if (ply > 0 && (verifierTripleRepetition(etat) || etat->compteurDemiCoups >= 100)) {
        return 0;
    }

    if (entree.hash == hashActuel && entree.profondeur >= profondeur && ply > 0) {
        int scoreTT = entree.score;
        if (abs(scoreTT) > SCORE_MAT - MAX_PLY) {
             scoreTT = (scoreTT > 0) ? (scoreTT - ply) : (scoreTT + ply);
        }
        if (entree.type == TT_EXACT) return scoreTT;
        if (entree.type == TT_LOWERBOUND) alpha = (alpha > scoreTT) ? alpha : scoreTT;
        if (entree.type == TT_UPPERBOUND) beta = (beta < scoreTT) ? beta : scoreTT;
        if (alpha >= beta) return scoreTT;
    }

    if (ply >= MAX_PLY) return evaluerPosition(etat);

    bool enEchec = estEnEchec(etat, etat->tourDeJeu);

    if (profondeur == 1 && !enEchec) {
        int evalRapide = evaluerPosition(etat);
        if (evalRapide + VALEUR_TOUR < alpha) {
            return alpha;
        }
    }


    CoupPossible coupsLegaux[256];
    int nbCoups = 0;
    genererEtTrierCoups(etat, coupsLegaux, &nbCoups, ply);
    if (nbCoups == 0) {
        if (enEchec) return -SCORE_MAT + ply;
        else return 0;
    }

    if (!enEchec && peutNullMove && profondeur >= 3 && (etat->materiel[etat->tourDeJeu] > VALEUR_TOUR)) {
         EtatEchiquier etatNullMove = *etat;
         etatNullMove.tourDeJeu = 1 - etat->tourDeJeu;
         etatNullMove.ciblePriseEnPassantX = -1;
         etatNullMove.ciblePriseEnPassantY = -1;
         etatNullMove.hash = calculerHashZobrist(&etatNullMove);
         int R = (profondeur > 6) ? 3 : 2;
         if (profondeur - 1 - R < 0) R = profondeur - 1;

         int scoreNull = -alphaBeta(&etatNullMove, profondeur - 1 - R, ply + 1, -beta, -beta + 1, false, tempsEcoule, heureDebut);
         if (stopRecherche) return 0;
         if (scoreNull >= beta) {
              tableTT[ttIndex] = (TranspositionEntree){hashActuel, beta, profondeur, TT_LOWERBOUND, {-1,-1,-1,-1,0,' '}};
              return beta;
         }
    }

    CoupPossible meilleurCoupLocal = coupsLegaux[0];

    int meilleurScore = -SCORE_INFINI;
    char typeTT = TT_UPPERBOUND;
    int coupsLegauxExplore = 0;

    for (int i = 0; i < nbCoups; i++) {
        EtatEchiquier etatSuivant;
        if (!appliquerCoupSimulation(&etatSuivant, etat, coupsLegaux[i].x1, coupsLegaux[i].y1, coupsLegaux[i].x2, coupsLegaux[i].y2, coupsLegaux[i].promotion)){
            continue;
        }
        coupsLegauxExplore++;
        int score;
        int extension = 0;
        if(enEchec) extension = 1;
        else if (coupsLegaux[i].promotion != ' ') extension = 1;

        if (i == 0) {
             score = -alphaBeta(&etatSuivant, profondeur - 1 + extension, ply + 1, -beta, -alpha, true, tempsEcoule, heureDebut);
        } else {
             bool capture = estCapture(etat, coupsLegaux[i]);
             int reduction = 0;
             if (profondeur >= 3 && i >= ((enEchec || extension) ? 4 : 2) && !capture && coupsLegaux[i].promotion == ' ' && !enEchec ) {
                  reduction = 1;
                  if (i >= ((enEchec || extension) ? 6 : 4) && profondeur >= 5 && coupsLegaux[i].score < SCORE_KILLER_2) reduction = (profondeur > 6) ? 2 : 1;
             }
             score = -alphaBeta(&etatSuivant, profondeur - 1 - reduction + extension, ply + 1, -alpha -1, -alpha, true, tempsEcoule, heureDebut);
             if (stopRecherche) return 0;
             if (score > alpha && score < beta) {
                   score = -alphaBeta(&etatSuivant, profondeur - 1 + extension, ply + 1, -beta, -alpha, true, tempsEcoule, heureDebut);
             }
        }
        if (stopRecherche) return 0;

        if (score > meilleurScore) {
             meilleurScore = score;
             meilleurCoupLocal = coupsLegaux[i];
        }
        if (meilleurScore > alpha) {
            alpha = meilleurScore;
            typeTT = TT_EXACT;
        }
        if (alpha >= beta) {
            typeTT = TT_LOWERBOUND;
            if (!estCapture(etat, coupsLegaux[i]) && coupsLegaux[i].promotion == ' ') {
                 enregistrerKillerMove(coupsLegaux[i], ply);
                 int pieceType = obtenirIndexTexturePieceNonSDL(etat->echiquier[coupsLegaux[i].x1][coupsLegaux[i].y1].symbole);
                 updateHistoryTable(etat->tourDeJeu, pieceType, coupsLegaux[i].x2 * 8 + coupsLegaux[i].y2, profondeur);
            }
            break;
        }
    }
    if (stopRecherche) return 0;

    int scoreFinal = meilleurScore;
    if (abs(scoreFinal) > SCORE_MAT - MAX_PLY && meilleurScore != -SCORE_INFINI) {
        scoreFinal = (scoreFinal > 0) ? (scoreFinal - ply) : (scoreFinal + ply);
    }
    if(meilleurScore != -SCORE_INFINI){
        tableTT[ttIndex] = (TranspositionEntree){hashActuel, scoreFinal, profondeur, typeTT, meilleurCoupLocal};
    }
    return meilleurScore;
}

CoupPossible tourIA(EtatEchiquier* etatActuel) {
    initialiserAI();
    tempsDebutTour = SDL_GetTicks();
    stopRecherche = false;
    bool tempsEcoule = false;
    CoupPossible meilleurCoupGlobal = {-1,-1,-1,-1, -SCORE_INFINI -1,' '};
    int scoreActuel = -SCORE_INFINI;
    int aspiration_delta_initial = VALEUR_PION / 3;
    int aspiration_delta = aspiration_delta_initial;

    int oppCouleur = 1 - etatActuel->tourDeJeu;
    bool estFinaleRoiSeul = estFinDePartieRoiSeulContrePieces(etatActuel, oppCouleur);

    if (estFinaleRoiSeul) {
        int nbDames = 0, nbTours = 0;
        for(int i=0; i<8; ++i) {
            for(int j=0; j<8; ++j) {
                if (etatActuel->echiquier[i][j].couleur == etatActuel->tourDeJeu) {
                    char s = toupper(etatActuel->echiquier[i][j].symbole);
                    if (s == 'D') {
                        nbDames++;
                    } else if (s == 'T') {
                        nbTours++;
                    }
                }
            }
        }
        if (nbDames >= 1) {
            meilleurCoupGlobal = trouverMatRoiDameContreRoi(etatActuel);
        } else if (nbTours >= 1) {
            meilleurCoupGlobal = trouverMatRoiTourContreRoi(etatActuel);
        }
        if (meilleurCoupGlobal.x1 != -1) {
            return meilleurCoupGlobal;
        }
    }

    int alpha = -SCORE_INFINI;
    int beta = SCORE_INFINI;

    for (int d = 1; d <= PROFONDEUR_MAX_ITERATIVE; ++d) {
        if (d > 1) {
             alpha = scoreActuel - aspiration_delta;
             beta = scoreActuel + aspiration_delta;
        }

        int scorePourD;
        while(true){
            scorePourD = alphaBeta(etatActuel, d, 0, alpha, beta, true, &tempsEcoule, tempsDebutTour);
            if (stopRecherche || tempsEcoule) break;

            if (scorePourD <= alpha) {
                alpha = -SCORE_INFINI;
                aspiration_delta *=2;
                if (alpha >= beta && d > 1) { beta = SCORE_INFINI; }
                else if (d == 1 && alpha >= beta) break;
                continue;
            }
            if (scorePourD >= beta) {
                beta = SCORE_INFINI;
                aspiration_delta *=2;
                if (alpha >= beta && d > 1) { alpha = -SCORE_INFINI; }
                else if (d == 1 && alpha >= beta) break;
                continue;
            }
            aspiration_delta = aspiration_delta_initial;
            break;
        }

        if (tempsEcoule || stopRecherche) break;

        unsigned long long hashActuelRacine = etatActuel->hash;
        int ttIndexRacine = hashActuelRacine % TAILLE_TABLE_TT;
        TranspositionEntree entreeRacine = tableTT[ttIndexRacine];

        if(entreeRacine.hash == hashActuelRacine && entreeRacine.meilleurCoup.x1 != -1) {
            meilleurCoupGlobal = entreeRacine.meilleurCoup;
            scoreActuel = scorePourD;
            meilleurCoupGlobal.score = scoreActuel;
        } else {
             if(meilleurCoupGlobal.x1 == -1 && d==1) {
                 CoupPossible coups[256]; int nb; genererEtTrierCoups(etatActuel, coups, &nb, 0);
                 if(nb > 0) { meilleurCoupGlobal = coups[0]; meilleurCoupGlobal.score = scorePourD; scoreActuel = scorePourD;}
                 else { return (CoupPossible){-1,-1,-1,-1,0,' '};}
             } else if (meilleurCoupGlobal.x1 == -1) {
                 return (CoupPossible){-1,-1,-1,-1,0,' '};
             }
             break;
        }
        if (abs(scoreActuel) >= SCORE_MAT - MAX_PLY && scoreActuel != -SCORE_INFINI && scoreActuel != SCORE_INFINI) break;
        if (SDL_GetTicks() - tempsDebutTour >= TEMPS_MAX_REFLEXION_MS) break;
    }

    if (meilleurCoupGlobal.x1 == -1) {
         CoupPossible coups[256]; int nb; genererEtTrierCoups(etatActuel, coups, &nb, 0);
         if(nb > 0) return coups[0];
         return (CoupPossible){-1,-1,-1,-1,0,' '};
    }
    return meilleurCoupGlobal;
}