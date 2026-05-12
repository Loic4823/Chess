#include "input.h"
#include "chess_logic.h"
#include "constants.h"
#include <string.h>
#include <SDL2/SDL_events.h>
#include <stdio.h>
#include <ctype.h>

void calculerCoupsValides(const EtatEchiquier* etat, int selX, int selY, bool coupsValides[8][8]) {
    memset(coupsValides, 0, sizeof(bool) * 8 * 8);

    if (!estPositionValide(selX, selY) || etat->echiquier[selX][selY].couleur != etat->tourDeJeu) {
        return;
    }

    PieceEchec pieceDepart = etat->echiquier[selX][selY];

    for (int x2 = 0; x2 < 8; ++x2) {
        for (int y2 = 0; y2 < 8; ++y2) {
            EtatEchiquier etatTest;
            bool estPromotionPotentielle = (toupper(pieceDepart.symbole) == 'P' &&
                                           ((etat->tourDeJeu == COULEUR_BLEU && x2 == 0) || (etat->tourDeJeu == COULEUR_ROUGE && x2 == 7)));
            
            char piecePourTestSim = estPromotionPotentielle ? 'D' : ' ';

            if (appliquerCoupSimulation(&etatTest, etat, selX, selY, x2, y2, piecePourTestSim)) {
                coupsValides[x2][y2] = true;
            }
        }
    }
}

char gererClicPromotion(const SDL_Event* e, int promX, int promY, int couleurJoueur) {
     if (e == NULL) return 0;
     if (e->type == SDL_QUIT) return '\0';
     if (e->type != SDL_MOUSEBUTTONDOWN) {
         return 0;
     }

    char choixPossibles[] = {'D', 'T', 'F', 'C'};
    SDL_Rect rectsChoix[4];

    int boiteChoixW = TAILLE_CASE * 2;
    int boiteChoixH = TAILLE_CASE * 2;
    int boiteChoixX = promY * TAILLE_CASE - TAILLE_CASE / 2;
    int boiteChoixY = (couleurJoueur == COULEUR_BLEU) ? promX * TAILLE_CASE : (promX * TAILLE_CASE - TAILLE_CASE);

    if (boiteChoixX < 0) boiteChoixX = 0;
    if (boiteChoixX > LARGEUR_PLATEAU - boiteChoixW) boiteChoixX = LARGEUR_PLATEAU - boiteChoixW;
    if (boiteChoixY < 0) boiteChoixY = 0;
    if (boiteChoixY > HAUTEUR_FENETRE - boiteChoixH) boiteChoixY = HAUTEUR_FENETRE - boiteChoixH;

    for(int i = 0; i < 2; ++i) {
         for (int j = 0; j < 2; ++j) {
             int idx = i * 2 + j;
             rectsChoix[idx].x = boiteChoixX + j * TAILLE_CASE;
             rectsChoix[idx].y = boiteChoixY + i * TAILLE_CASE;
             rectsChoix[idx].w = TAILLE_CASE;
             rectsChoix[idx].h = TAILLE_CASE;
         }
    }

    SDL_Point posSouris = {e->button.x, e->button.y};
    for (int i = 0; i < 4; ++i) {
        if (SDL_PointInRect(&posSouris, &rectsChoix[i])) {
            return choixPossibles[i];
        }
    }
    return 0;
}

bool gererSaisieTexteSDL(SDL_Event* e, char* buffer, int bufferSize, bool* saisieTerminee) {
    bool modifie = false;
    if (!buffer || bufferSize <= 0 || !saisieTerminee || !e) return false;

    *saisieTerminee = false;

    if (e->type == SDL_KEYDOWN) {
        if (e->key.keysym.sym == SDLK_BACKSPACE && strlen(buffer) > 0) {
            buffer[strlen(buffer) - 1] = '\0';
            modifie = true;
        } else if (e->key.keysym.sym == SDLK_RETURN || e->key.keysym.sym == SDLK_KP_ENTER) {
            *saisieTerminee = true;
            modifie = true;
        }
    } else if (e->type == SDL_TEXTINPUT) {
        if (strlen(buffer) + strlen(e->text.text) < (size_t)bufferSize) {
            strcat(buffer, e->text.text);
            modifie = true;
        }
    }
    return modifie;
}