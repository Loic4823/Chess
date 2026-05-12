#ifndef GRAPHICS_H
#define GRAPHICS_H

#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <stdbool.h>
#include "types.h"
#include "constants.h"

extern SDL_Window* gFenetre;
extern SDL_Renderer* gRendu;

extern SDL_Texture* gTexturesPieces[2][6];
extern SDL_Texture* gTextureSurlignage;
extern SDL_Texture* gTextureSurlignageDernierCoup;
extern SDL_Texture* gTextureCoupValideCercle;
extern SDL_Texture* gTextureSurlignageEchec;

extern TTF_Font* gPolice;
extern TTF_Font* gPolicePetite;
extern TTF_Font* gPoliceGrande;

extern int gScrollOffsetY;
extern int gHauteurTotaleRegles;

bool initSDL();
bool chargerMedias();
void fermerSDL();
SDL_Texture* creerTextureTexte(const char* texte, SDL_Color couleur, TTF_Font* police);
void rendreJeu(const EtatEchiquier* etat, int selectionX, int selectionY, const bool coupsValides[8][8], EtatJeu etatJeuActuel, const char* messageTemporaire, const char* nomBleu, const char* nomRouge);
void rendreInterfaceChoixPromotion(int promX, int promY, int couleurJoueur);
void rendreMenuPrincipal();
void rendreMenuCharger(bool slots_existants[NB_EMPLACEMENTS_SAUVEGARDE], char noms_sauvegardes[NB_EMPLACEMENTS_SAUVEGARDE][MAX_NOM_SAUVEGARDE]);
void rendreMenuOptionsCharger(int slotSelectionne, const char* nomSauvegarde);
void rendreMenuSauvegarder();
void rendreSaisieTexte(const char* instruction, const char* buffer, const char* titrePopup);
void rendreRegles();
void calculerHauteurRegles();

#endif