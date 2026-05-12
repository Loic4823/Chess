#ifndef TYPES_H
#define TYPES_H

#include <stdbool.h>
#include <stdint.h>
#include "constants.h"

typedef struct {
    char symbole;
    int couleur;
} PieceEchec;

typedef struct {
    int x1, y1;
    int x2, y2;
    int score;
    char promotion;
} CoupPossible;

typedef struct EtatEchiquier {
    PieceEchec echiquier[8][8];
    int tourDeJeu;
    bool roiBleuDeplace;
    bool tourBleueA_Deplacee;
    bool tourBleueH_Deplacee;
    bool roiRougeDeplace;
    bool tourRougeA_Deplacee;
    bool tourRougeH_Deplacee;
    int ciblePriseEnPassantX;
    int ciblePriseEnPassantY;
    int compteurDemiCoups;
    int numeroCoupComplet;
    int dernierCoupX1, dernierCoupY1;
    int dernierCoupX2, dernierCoupY2;
    char dernierCoupSymbolePiece;
    bool dernierCoupEtaitCapture;
    bool dernierCoupEtaitPionDeuxPas;
    int materiel[2];
    int nbFous[2];
    uint64_t hash;
} EtatEchiquier;

typedef struct {
    unsigned int magic;
    char nomSauvegarde[MAX_NOM_SAUVEGARDE];
    int gameMode;
    EtatEchiquier etat;
} SauvegardePartie;

typedef enum {
    ETAT_JEU_MENU,
    ETAT_JEU_MENU_CHARGER,
    ETAT_JEU_MENU_CHARGER_OPTIONS,
    ETAT_JEU_MENU_CHARGER_RENOMMER,
    ETAT_JEU_MENU_CHARGER_CONFIRM_DELETE,
    ETAT_JEU_AFFICHER_REGLES,
    ETAT_JEU_SAISIE_NOM_J1,
    ETAT_JEU_SAISIE_NOM_J2,
    ETAT_JEU_EN_COURS,
    ETAT_JEU_SAUVEGARDER,
    ETAT_JEU_CHOIX_PROMOTION,
    ETAT_JEU_FIN_PARTIE,
    ETAT_JEU_MESSAGE_TEMPORAIRE
} EtatJeu;

typedef struct {
    uint64_t hash;
    int score;
    int profondeur;
    char type;
    CoupPossible meilleurCoup;
} TranspositionEntree;

#endif