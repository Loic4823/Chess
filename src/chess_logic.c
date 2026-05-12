#include "chess_logic.h"
#include "constants.h"
#include "ai.h"
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <math.h>

EtatEchiquier historique[MAX_HISTORIQUE];
int compteurHistorique = 0;
static int historiqueTete = 0;

EtatEchiquier initialiserEtatEchiquier() {
    EtatEchiquier etat;
    memset(&etat, 0, sizeof(EtatEchiquier));

    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            etat.echiquier[i][j] = (PieceEchec){' ', COULEUR_VIDE};
        }
    }

    etat.echiquier[7][0] = (PieceEchec){'T', COULEUR_BLEU}; etat.echiquier[7][7] = (PieceEchec){'T', COULEUR_BLEU};
    etat.echiquier[7][1] = (PieceEchec){'C', COULEUR_BLEU}; etat.echiquier[7][6] = (PieceEchec){'C', COULEUR_BLEU};
    etat.echiquier[7][2] = (PieceEchec){'F', COULEUR_BLEU}; etat.echiquier[7][5] = (PieceEchec){'F', COULEUR_BLEU};
    etat.echiquier[7][3] = (PieceEchec){'D', COULEUR_BLEU}; etat.echiquier[7][4] = (PieceEchec){'R', COULEUR_BLEU};
    for (int i = 0; i < 8; i++) { etat.echiquier[6][i] = (PieceEchec){'P', COULEUR_BLEU}; }

    etat.echiquier[0][0] = (PieceEchec){'T', COULEUR_ROUGE}; etat.echiquier[0][7] = (PieceEchec){'T', COULEUR_ROUGE};
    etat.echiquier[0][1] = (PieceEchec){'C', COULEUR_ROUGE}; etat.echiquier[0][6] = (PieceEchec){'C', COULEUR_ROUGE};
    etat.echiquier[0][2] = (PieceEchec){'F', COULEUR_ROUGE}; etat.echiquier[0][5] = (PieceEchec){'F', COULEUR_ROUGE};
    etat.echiquier[0][3] = (PieceEchec){'D', COULEUR_ROUGE}; etat.echiquier[0][4] = (PieceEchec){'R', COULEUR_ROUGE};
    for (int i = 0; i < 8; i++) { etat.echiquier[1][i] = (PieceEchec){'P', COULEUR_ROUGE}; }

    etat.tourDeJeu = COULEUR_BLEU;
    etat.roiBleuDeplace = false; etat.tourBleueA_Deplacee = false; etat.tourBleueH_Deplacee = false;
    etat.roiRougeDeplace = false; etat.tourRougeA_Deplacee = false; etat.tourRougeH_Deplacee = false;
    etat.ciblePriseEnPassantX = -1; etat.ciblePriseEnPassantY = -1;
    etat.compteurDemiCoups = 0;
    etat.numeroCoupComplet = 1;
    etat.dernierCoupX1 = -1; etat.dernierCoupY1 = -1; etat.dernierCoupX2 = -1; etat.dernierCoupY2 = -1;
    etat.dernierCoupSymbolePiece = ' ';
    etat.dernierCoupEtaitCapture = false;
    etat.dernierCoupEtaitPionDeuxPas = false;

    etat.materiel[COULEUR_BLEU] = 2*VALEUR_TOUR + 2*VALEUR_CAVALIER + 2*VALEUR_FOU + VALEUR_DAME + 8*VALEUR_PION;
    etat.materiel[COULEUR_ROUGE] = etat.materiel[COULEUR_BLEU];
    etat.nbFous[COULEUR_BLEU] = 2;
    etat.nbFous[COULEUR_ROUGE] = 2;
    etat.hash = calculerHashZobrist(&etat);

    compteurHistorique = 0;
    historiqueTete = 0;
    enregistrerEtat(&etat);
    return etat;
}

bool estPositionValide(int x, int y) {
    return x >= 0 && x < 8 && y >= 0 && y < 8;
}

int obtenirValeurMateriel(char symbole) {
    switch (toupper(symbole)) {
        case 'P': return VALEUR_PION;
        case 'C': return VALEUR_CAVALIER;
        case 'F': return VALEUR_FOU;
        case 'T': return VALEUR_TOUR;
        case 'D': return VALEUR_DAME;
        default: return 0;
    }
}

bool estCaseAttaquee(const EtatEchiquier* etat, int x, int y, int couleurAttaquant) {
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            PieceEchec piece = etat->echiquier[i][j];
            if (piece.symbole != ' ' && piece.couleur == couleurAttaquant) {
                if (estCoupValide(etat, i, j, x, y, couleurAttaquant, true)) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool estCoupValide(const EtatEchiquier* etat, int x1, int y1, int x2, int y2, int tourDeJeu, bool verifSeulement) {
    if (!estPositionValide(x1, y1) || !estPositionValide(x2, y2)) return false;

    PieceEchec pieceDepart = etat->echiquier[x1][y1];
    if (pieceDepart.symbole == ' ' || pieceDepart.couleur != tourDeJeu) return false;

    PieceEchec pieceDestination = etat->echiquier[x2][y2];
    if (pieceDestination.symbole != ' ' && pieceDestination.couleur == tourDeJeu) return false;

    int dx = x2 - x1;
    int dy = y2 - y1;
    int abs_dx = abs(dx);
    int abs_dy = abs(dy);
    char symbole = toupper(pieceDepart.symbole);

    switch (symbole) {
        case 'P': {
            int directionAvant = (pieceDepart.couleur == COULEUR_BLEU) ? -1 : 1;
            int rangDepart = (pieceDepart.couleur == COULEUR_BLEU) ? 6 : 1;

            if (dy == 0 && dx == directionAvant && pieceDestination.symbole == ' ') {
                return true;
            }
            if (dy == 0 && x1 == rangDepart && dx == 2 * directionAvant && pieceDestination.symbole == ' ' && etat->echiquier[x1 + directionAvant][y1].symbole == ' ') {
                return true;
            }
            if (abs_dy == 1 && dx == directionAvant && pieceDestination.symbole != ' ' && pieceDestination.couleur != tourDeJeu) {
                 return true;
            }
             if (abs_dy == 1 && dx == directionAvant && pieceDestination.symbole == ' ' && x2 == etat->ciblePriseEnPassantX && y2 == etat->ciblePriseEnPassantY) {
                 int rangAttaquantRequis = (tourDeJeu == COULEUR_BLEU) ? 3 : 4;
                 if (x1 == rangAttaquantRequis) {
                     return true;
                 }
             }
            return false;
        }
        case 'T': {
            if (dx == 0 || dy == 0) {
                int pasX = (dx == 0) ? 0 : (dx > 0 ? 1 : -1);
                int pasY = (dy == 0) ? 0 : (dy > 0 ? 1 : -1);
                int curX = x1 + pasX;
                int curY = y1 + pasY;
                while (curX != x2 || curY != y2) {
                    if (!estPositionValide(curX, curY) || etat->echiquier[curX][curY].symbole != ' ') return false;
                    curX += pasX;
                    curY += pasY;
                }
                return true;
            }
            return false;
        }
        case 'C': {
            return (abs_dx == 2 && abs_dy == 1) || (abs_dx == 1 && abs_dy == 2);
        }
        case 'F': {
            if (abs_dx == abs_dy) {
                int pasX = (dx > 0) ? 1 : -1;
                int pasY = (dy > 0) ? 1 : -1;
                int curX = x1 + pasX;
                int curY = y1 + pasY;
                 while (curX != x2 || curY != y2) {
                     if (!estPositionValide(curX, curY) || etat->echiquier[curX][curY].symbole != ' ') return false;
                     curX += pasX;
                     curY += pasY;
                 }
                return true;
            }
            return false;
        }
        case 'D': {
            if (dx == 0 || dy == 0 || abs_dx == abs_dy) {
                int pasX = (dx == 0) ? 0 : (dx > 0 ? 1 : -1);
                int pasY = (dy == 0) ? 0 : (dy > 0 ? 1 : -1);
                int curX = x1 + pasX;
                int curY = y1 + pasY;
                while (curX != x2 || curY != y2) {
                    if (!estPositionValide(curX, curY) || etat->echiquier[curX][curY].symbole != ' ') return false;
                    curX += pasX;
                    curY += pasY;
                }
                return true;
            }
            return false;
        }
        case 'R': {
            if (abs_dx <= 1 && abs_dy <= 1) {
                return true;
            }
            if (!verifSeulement && dx == 0 && abs_dy == 2) {
                int roiStartX = (tourDeJeu == COULEUR_BLEU) ? 7 : 0;
                int roiStartY = 4;

                if (x1 != roiStartX || y1 != roiStartY) return false;

                bool roiADejaBouge = (tourDeJeu == COULEUR_BLEU) ? etat->roiBleuDeplace : etat->roiRougeDeplace;
                if (roiADejaBouge || estEnEchec(etat, tourDeJeu)) return false;

                if (dy == 2) {
                     bool tourH_ADejaBouge = (tourDeJeu == COULEUR_BLEU) ? etat->tourBleueH_Deplacee : etat->tourRougeH_Deplacee;
                     int tourY = 7;
                      if (tourH_ADejaBouge || !estPositionValide(x1,y1+1) || !estPositionValide(x1,y1+2) || !estPositionValide(x1,tourY)) return false;
                      if (etat->echiquier[x1][y1 + 1].symbole != ' ' || etat->echiquier[x1][y1 + 2].symbole != ' ' || toupper(etat->echiquier[x1][tourY].symbole) != 'T' || etat->echiquier[x1][tourY].couleur != tourDeJeu) return false;
                      if (estCaseAttaquee(etat, x1, y1 + 1, 1 - tourDeJeu) || estCaseAttaquee(etat, x1, y1 + 2, 1 - tourDeJeu)) return false;
                     return true;
                } else if (dy == -2) {
                     bool tourA_ADejaBouge = (tourDeJeu == COULEUR_BLEU) ? etat->tourBleueA_Deplacee : etat->tourRougeA_Deplacee;
                     int tourY = 0;
                      if (tourA_ADejaBouge || !estPositionValide(x1,y1-1) || !estPositionValide(x1,y1-2) || !estPositionValide(x1,y1-3) || !estPositionValide(x1,tourY)) return false;
                      if (etat->echiquier[x1][y1 - 1].symbole != ' ' || etat->echiquier[x1][y1 - 2].symbole != ' ' || etat->echiquier[x1][y1 - 3].symbole != ' ' || toupper(etat->echiquier[x1][tourY].symbole) != 'T' || etat->echiquier[x1][tourY].couleur != tourDeJeu) return false;
                      if (estCaseAttaquee(etat, x1, y1 - 1, 1 - tourDeJeu) || estCaseAttaquee(etat, x1, y1 - 2, 1 - tourDeJeu)) return false;
                     return true;
                }
            }
            return false;
        }
        default: return false;
    }
}

bool appliquerCoupSimulation(EtatEchiquier* nouvelEtat, const EtatEchiquier* ancienEtat, int x1, int y1, int x2, int y2, char piecePromotion) {
    if (!estCoupValide(ancienEtat, x1, y1, x2, y2, ancienEtat->tourDeJeu, false)) {
         return false;
    }

    memcpy(nouvelEtat, ancienEtat, sizeof(EtatEchiquier));

    PieceEchec pieceADeplacer = nouvelEtat->echiquier[x1][y1];
    PieceEchec pieceCapturee = nouvelEtat->echiquier[x2][y2];
    int tourActuel = nouvelEtat->tourDeJeu;
    int couleurAdv = 1 - tourActuel;
    char symbole = toupper(pieceADeplacer.symbole);
    bool estCapture = (pieceCapturee.symbole != ' ');
    bool estMouvementPion = (symbole == 'P');
    bool estRoque = (symbole == 'R' && abs(y1 - y2) == 2);
    bool estPionDeuxPas = estMouvementPion && abs(x1 - x2) == 2;
    bool estPromotion = estMouvementPion && (x2 == 0 || x2 == 7);
    bool estPriseEnPassant = estMouvementPion && abs(x1 - x2) == 1 && abs(y1 - y2) == 1 && !estCapture && x2 == ancienEtat->ciblePriseEnPassantX && y2 == ancienEtat->ciblePriseEnPassantY;

    nouvelEtat->echiquier[x2][y2] = pieceADeplacer;
    nouvelEtat->echiquier[x1][y1] = (PieceEchec){' ', COULEUR_VIDE};

    if (estCapture) {
        nouvelEtat->materiel[couleurAdv] -= obtenirValeurMateriel(pieceCapturee.symbole);
        if (toupper(pieceCapturee.symbole) == 'F') nouvelEtat->nbFous[couleurAdv]--;
    }

    if (estPriseEnPassant) {
        int pionCaptureX = x1;
        int pionCaptureY = y2;
        if (estPositionValide(pionCaptureX, pionCaptureY)) {
            PieceEchec pionEP = nouvelEtat->echiquier[pionCaptureX][pionCaptureY];
            if(toupper(pionEP.symbole) == 'P') {
                 nouvelEtat->materiel[couleurAdv] -= VALEUR_PION;
            }
           nouvelEtat->echiquier[pionCaptureX][pionCaptureY] = (PieceEchec){' ', COULEUR_VIDE};
           estCapture = true;
        }
    }
    else if (estRoque) {
        int tourY_depart = (y2 > y1) ? 7 : 0;
        int tourY_fin = (y2 > y1) ? y2 - 1 : y2 + 1;
         if (estPositionValide(x1, tourY_depart) && estPositionValide(x1, tourY_fin)) {
             PieceEchec tour = nouvelEtat->echiquier[x1][tourY_depart];
             nouvelEtat->echiquier[x1][tourY_fin] = tour;
             nouvelEtat->echiquier[x1][tourY_depart] = (PieceEchec){' ', COULEUR_VIDE};
         }
    }

    if (estPromotion) {
        char promo = toupper(piecePromotion);
        if (promo != 'D' && promo != 'T' && promo != 'F' && promo != 'C') promo = 'D';
        nouvelEtat->echiquier[x2][y2].symbole = promo;
        nouvelEtat->materiel[tourActuel] -= VALEUR_PION;
        nouvelEtat->materiel[tourActuel] += obtenirValeurMateriel(promo);
        if (promo == 'F') nouvelEtat->nbFous[tourActuel]++;
    }

    if (estEnEchec(nouvelEtat, tourActuel)) {
        return false;
    }

    if (symbole == 'R') {
        if (tourActuel == COULEUR_BLEU) nouvelEtat->roiBleuDeplace = true;
        else nouvelEtat->roiRougeDeplace = true;
    } else if (symbole == 'T') {
         if (x1 == 7 && y1 == 0) nouvelEtat->tourBleueA_Deplacee = true;
         else if (x1 == 7 && y1 == 7) nouvelEtat->tourBleueH_Deplacee = true;
         else if (x1 == 0 && y1 == 0) nouvelEtat->tourRougeA_Deplacee = true;
         else if (x1 == 0 && y1 == 7) nouvelEtat->tourRougeH_Deplacee = true;
    }
    if (toupper(pieceCapturee.symbole) == 'T') {
         if (x2 == 7 && y2 == 0) nouvelEtat->tourBleueA_Deplacee = true;
         else if (x2 == 7 && y2 == 7) nouvelEtat->tourBleueH_Deplacee = true;
         else if (x2 == 0 && y2 == 0) nouvelEtat->tourRougeA_Deplacee = true;
         else if (x2 == 0 && y2 == 7) nouvelEtat->tourRougeH_Deplacee = true;
    }

    if (estMouvementPion || estCapture) {
        nouvelEtat->compteurDemiCoups = 0;
    } else {
        nouvelEtat->compteurDemiCoups = ancienEtat->compteurDemiCoups + 1;
    }

    nouvelEtat->ciblePriseEnPassantX = -1;
    nouvelEtat->ciblePriseEnPassantY = -1;
    if (estPionDeuxPas) {
        nouvelEtat->ciblePriseEnPassantX = (x1 + x2) / 2;
        nouvelEtat->ciblePriseEnPassantY = y1;
        bool peutEtreAttaque = false;
        int rangAttaquant = x2;
        if (y1 > 0 && estPositionValide(rangAttaquant, y1 - 1) && toupper(nouvelEtat->echiquier[rangAttaquant][y1 - 1].symbole) == 'P' && nouvelEtat->echiquier[rangAttaquant][y1 - 1].couleur == couleurAdv) peutEtreAttaque = true;
        if (!peutEtreAttaque && y1 < 7 && estPositionValide(rangAttaquant, y1 + 1) && toupper(nouvelEtat->echiquier[rangAttaquant][y1 + 1].symbole) == 'P' && nouvelEtat->echiquier[rangAttaquant][y1 + 1].couleur == couleurAdv) peutEtreAttaque = true;
        if (!peutEtreAttaque) {
             nouvelEtat->ciblePriseEnPassantX = -1;
             nouvelEtat->ciblePriseEnPassantY = -1;
        }
    }

    nouvelEtat->tourDeJeu = couleurAdv;

    if (tourActuel == COULEUR_ROUGE) {
         nouvelEtat->numeroCoupComplet = ancienEtat->numeroCoupComplet + 1;
    } else {
         nouvelEtat->numeroCoupComplet = ancienEtat->numeroCoupComplet;
    }

    nouvelEtat->dernierCoupX1 = x1; nouvelEtat->dernierCoupY1 = y1;
    nouvelEtat->dernierCoupX2 = x2; nouvelEtat->dernierCoupY2 = y2;
    nouvelEtat->dernierCoupSymbolePiece = nouvelEtat->echiquier[x2][y2].symbole;
    nouvelEtat->dernierCoupEtaitCapture = estCapture || estPriseEnPassant;
    nouvelEtat->dernierCoupEtaitPionDeuxPas = estPionDeuxPas;

    nouvelEtat->hash = calculerHashZobrist(nouvelEtat);

    return true;
}

bool estEnEchec(const EtatEchiquier* etat, int tourDeJeu) {
    int roiX = -1, roiY = -1;
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            if (toupper(etat->echiquier[i][j].symbole) == 'R' && etat->echiquier[i][j].couleur == tourDeJeu) {
                roiX = i; roiY = j; break;
            }
        }
        if (roiX != -1) break;
    }
    if (roiX == -1) {
         return false;
    }
    return estCaseAttaquee(etat, roiX, roiY, 1 - tourDeJeu);
}

bool joueurPeutJouer(const EtatEchiquier* etat) {
    for (int x1 = 0; x1 < 8; x1++) {
        for (int y1 = 0; y1 < 8; y1++) {
            if (etat->echiquier[x1][y1].couleur == etat->tourDeJeu) {
                for (int x2 = 0; x2 < 8; x2++) {
                    for (int y2 = 0; y2 < 8; y2++) {
                        EtatEchiquier etatSuivant;
                        bool estPotentielPromotion = (toupper(etat->echiquier[x1][y1].symbole) == 'P' &&
                                                     ((etat->tourDeJeu == COULEUR_BLEU && x2 == 0) || (etat->tourDeJeu == COULEUR_ROUGE && x2 == 7)));

                        if (estPotentielPromotion) {
                            char promotions[] = {'D', 'T', 'F', 'C'};
                            for (int p = 0; p < 4; ++p) {
                                if (appliquerCoupSimulation(&etatSuivant, etat, x1, y1, x2, y2, promotions[p])) {
                                     return true;
                                }
                            }
                        } else {
                            if (appliquerCoupSimulation(&etatSuivant, etat, x1, y1, x2, y2, ' ')) {
                                 return true;
                            }
                        }
                    }
                }
            }
        }
    }
    return false;
}

bool estMaterielInsuffisant(const EtatEchiquier* etat) {
     if (etat->materiel[COULEUR_BLEU] > (VALEUR_PION + VALEUR_CAVALIER) && etat->materiel[COULEUR_ROUGE] > (VALEUR_PION + VALEUR_CAVALIER) ) return false;
     if (etat->materiel[COULEUR_BLEU] > VALEUR_TOUR || etat->materiel[COULEUR_ROUGE] > VALEUR_TOUR) return false;
     if (etat->materiel[COULEUR_BLEU] > (VALEUR_PION + VALEUR_FOU + VALEUR_CAVALIER) || etat->materiel[COULEUR_ROUGE] > (VALEUR_PION + VALEUR_FOU + VALEUR_CAVALIER)) return false;

    int cavaliersBleus = 0, fousBleus = 0;
    int cavaliersRouges = 0, fousRouges = 0;
    int fousCasesClairesBleus = 0, fousCasesFonceesBleus = 0;
    int fousCasesClairesRouges = 0, fousCasesFonceesRouges = 0;

    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            PieceEchec p = etat->echiquier[i][j];
            char s = toupper(p.symbole);
            if (s == 'P' || s == 'T' || s == 'D') return false;

            if (p.couleur == COULEUR_BLEU) {
                 if (s == 'C') cavaliersBleus++;
                 else if (s == 'F') {
                     fousBleus++;
                     if ((i + j) % 2 == 0) fousCasesFonceesBleus++;
                     else fousCasesClairesBleus++;
                 }
            } else if (p.couleur == COULEUR_ROUGE) {
                 if (s == 'C') cavaliersRouges++;
                 else if (s == 'F') {
                     fousRouges++;
                      if ((i + j) % 2 == 0) fousCasesFonceesRouges++;
                      else fousCasesClairesRouges++;
                 }
            }
        }
    }

    int totalMineuresBleues = cavaliersBleus + fousBleus;
    int totalMineuresRouges = cavaliersRouges + fousRouges;
    int totalPiecesMineures = totalMineuresBleues + totalMineuresRouges;

    if (totalPiecesMineures == 0) return true;
    if (totalPiecesMineures == 1) return true;
    if (totalMineuresBleues == 1 && fousBleus == 1 && totalMineuresRouges == 1 && fousRouges == 1) {
         bool tousSurClair = (fousCasesClairesBleus == 1 && fousCasesClairesRouges == 1);
         bool tousSurFonce = (fousCasesFonceesBleus == 1 && fousCasesFonceesRouges == 1);
         if (tousSurClair || tousSurFonce) return true;
    }

    return false;
}

static bool sontEchiquiersIdentiques(const PieceEchec p1[8][8], const PieceEchec p2[8][8]) {
    return memcmp(p1, p2, 8 * 8 * sizeof(PieceEchec)) == 0;
}

bool sontEtatsIdentiques(const EtatEchiquier* s1, const EtatEchiquier* s2) {
    if (s1->tourDeJeu != s2->tourDeJeu) return false;
    if (!sontEchiquiersIdentiques(s1->echiquier, s2->echiquier)) return false;
    if (s1->roiBleuDeplace != s2->roiBleuDeplace || s1->tourBleueA_Deplacee != s2->tourBleueA_Deplacee || s1->tourBleueH_Deplacee != s2->tourBleueH_Deplacee) return false;
    if (s1->roiRougeDeplace != s2->roiRougeDeplace || s1->tourRougeA_Deplacee != s2->tourRougeA_Deplacee || s1->tourRougeH_Deplacee != s2->tourRougeH_Deplacee) return false;
    if (s1->ciblePriseEnPassantX != s2->ciblePriseEnPassantX || s1->ciblePriseEnPassantY != s2->ciblePriseEnPassantY) return false;
    return true;
}

void enregistrerEtat(const EtatEchiquier* etat) {
    historique[historiqueTete] = *etat;
    historiqueTete = (historiqueTete + 1) % MAX_HISTORIQUE;
    if (compteurHistorique < MAX_HISTORIQUE) {
        compteurHistorique++;
    }
}

bool verifierTripleRepetition(const EtatEchiquier* etatActuel) {
    if (compteurHistorique < 4) {
        return false;
    }

    int repetitions = 0;
    int etatsDansSequenceReversible = etatActuel->compteurDemiCoups;

    if (etatsDansSequenceReversible == 0 && compteurHistorique > 0) {
        return false;
    }
    
    for (int k = 0; k < compteurHistorique; ++k) {
        if (k >= etatsDansSequenceReversible) {
            break;
        }

        int indicePhysique = (historiqueTete - 1 - k + MAX_HISTORIQUE) % MAX_HISTORIQUE;

        if (historique[indicePhysique].hash == etatActuel->hash) {
            if (sontEtatsIdentiques(&historique[indicePhysique], etatActuel)) {
                repetitions++;
                if (repetitions >= 2) {
                    return true;
                }
            }
        }
    }
    return false;
}