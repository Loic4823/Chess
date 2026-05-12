#ifndef CHESS_LOGIC_H
#define CHESS_LOGIC_H

#include "types.h"
#include <stdbool.h>

EtatEchiquier initialiserEtatEchiquier();
bool estPositionValide(int x, int y);
int obtenirValeurMateriel(char symbole);
bool estEnEchec(const EtatEchiquier* etat, int tourDeJeu);
bool estCoupValide(const EtatEchiquier* etat, int x1, int y1, int x2, int y2, int tourDeJeu, bool verifSeulement);
bool estCaseAttaquee(const EtatEchiquier* etat, int x, int y, int couleurAttaquant);
bool appliquerCoupSimulation(EtatEchiquier* nouvelEtat, const EtatEchiquier* ancienEtat, int x1, int y1, int x2, int y2, char piecePromotion);
bool joueurPeutJouer(const EtatEchiquier* etat);
bool estMaterielInsuffisant(const EtatEchiquier* etat);
bool sontEtatsIdentiques(const EtatEchiquier* s1, const EtatEchiquier* s2);
void enregistrerEtat(const EtatEchiquier* etat);
bool verifierTripleRepetition(const EtatEchiquier* etatActuel);

extern EtatEchiquier historique[MAX_HISTORIQUE];
extern int compteurHistorique;

#endif