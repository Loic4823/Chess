#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <SDL2/SDL_ttf.h>
#include <omp.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#include <errno.h>
#endif

#include "types.h"
#include "constants.h"
#include "graphics.h"
#include "chess_logic.h"
#include "ai.h"
#include "input.h"
#include "save_load.h"

char messageTemp[256] = "";
Uint32 finMessageTemp = 0;
char saisieTexteBuffer[MAX_SAISIE_BUFFER] = "";
int slotActifPourOptions = -1;

void afficherMessageTemporaire(const char* message, Uint32 duree) {
    strncpy(messageTemp, message, sizeof(messageTemp) - 1);
    messageTemp[sizeof(messageTemp) - 1] = '\0';
    finMessageTemp = SDL_GetTicks() + duree;
}

static void verifierFinJeu(EtatEchiquier* etat, EtatJeu* etatJeuActuel, bool* quitterPartie, const char* nomJoueurQuiAVientDeJouer) {
    if (*quitterPartie) return;

    if (!joueurPeutJouer(etat)) {
        char msgFin[100];
        if (estEnEchec(etat, etat->tourDeJeu)) {
            snprintf(msgFin, sizeof(msgFin), "%s Gagne (Mat)", nomJoueurQuiAVientDeJouer);
        } else {
            snprintf(msgFin, sizeof(msgFin), "Nul (Pat)");
        }
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "Fin de partie", msgFin, gFenetre);
        *etatJeuActuel = ETAT_JEU_FIN_PARTIE;
        *quitterPartie = true;
    } else if (estMaterielInsuffisant(etat) || etat->compteurDemiCoups >= 100 || verifierTripleRepetition(etat)) {
        const char* raisonNulle = (etat->compteurDemiCoups >= 100) ? "50 coups" : (verifierTripleRepetition(etat) ? "Répétition" : "Matériel insuffisant");
        char msgFin[100];
        snprintf(msgFin, sizeof(msgFin), "Nul (%s)", raisonNulle);
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_INFORMATION, "Fin de partie", msgFin, gFenetre);
        *etatJeuActuel = ETAT_JEU_FIN_PARTIE;
        *quitterPartie = true;
    }
}

static void lancerPartieSDL(EtatEchiquier* etatInitial, bool modeIA) {
    EtatEchiquier etat;
    bool etatCharge = (etatInitial != NULL);

    char nomJoueurBleu[MAX_NOM_JOUEUR];
    char nomJoueurRouge[MAX_NOM_JOUEUR];

    strncpy(nomJoueurBleu, "Joueur Blancs", MAX_NOM_JOUEUR - 1);
    nomJoueurBleu[MAX_NOM_JOUEUR - 1] = '\0';
    strncpy(nomJoueurRouge, "Joueur Noirs", MAX_NOM_JOUEUR - 1);
    nomJoueurRouge[MAX_NOM_JOUEUR - 1] = '\0';

    if (modeIA) {
        strncpy(nomJoueurBleu, "Joueur (Blancs)", MAX_NOM_JOUEUR - 1);
        nomJoueurBleu[MAX_NOM_JOUEUR - 1] = '\0';
        strncpy(nomJoueurRouge, "IA (Noirs)", MAX_NOM_JOUEUR - 1);
        nomJoueurRouge[MAX_NOM_JOUEUR - 1] = '\0';
    }

    if (!etatCharge) {
        etat = initialiserEtatEchiquier();
        compteurHistorique = 0;
        enregistrerEtat(&etat);
    } else {
        memcpy(&etat, etatInitial, sizeof(EtatEchiquier));
        compteurHistorique = 0;
        enregistrerEtat(&etat);
        if (modeIA) {
             strncpy(nomJoueurBleu, "Joueur (Blancs)", MAX_NOM_JOUEUR -1);
             nomJoueurBleu[MAX_NOM_JOUEUR-1] = '\0';
             strncpy(nomJoueurRouge, "IA (Noirs)", MAX_NOM_JOUEUR -1);
             nomJoueurRouge[MAX_NOM_JOUEUR-1] = '\0';
        } else {
             strncpy(nomJoueurBleu, "Joueur Blancs (C)", MAX_NOM_JOUEUR -1);
             nomJoueurBleu[MAX_NOM_JOUEUR-1] = '\0';
             strncpy(nomJoueurRouge, "Joueur Noirs (C)", MAX_NOM_JOUEUR -1);
             nomJoueurRouge[MAX_NOM_JOUEUR-1] = '\0';
        }
    }

    bool quitterPartie = false;
    SDL_Event e;
    int selectionX = -1, selectionY = -1;
    bool coupsValides[8][8] = {{false}};
    EtatJeu etatJeuActuel = ETAT_JEU_EN_COURS;
    int promoChoixX = -1, promoChoixY = -1;
    int promoSelOriginalX = -1, promoSelOriginalY = -1;
    saisieTexteBuffer[0] = '\0';

    bool tourJoueurHumain = true; 
    bool iaDoitJouer = false;

    if (modeIA) {
        tourJoueurHumain = (etat.tourDeJeu == COULEUR_BLEU); 
        iaDoitJouer = (etat.tourDeJeu == COULEUR_ROUGE);    
    }

    if (!modeIA && !etatCharge) {
        etatJeuActuel = ETAT_JEU_SAISIE_NOM_J1; 
        SDL_StartTextInput();
    }

    while (!quitterPartie) {
        Uint32 debutTicks = SDL_GetTicks();
        bool renduNecessaireThisFrame = false; 
        bool actionEffectueeCeTour = false;
        
        char nomDuJoueurQuiJoueMaintenant[MAX_NOM_JOUEUR];
        if (etat.tourDeJeu == COULEUR_BLEU) {
            strncpy(nomDuJoueurQuiJoueMaintenant, nomJoueurBleu, MAX_NOM_JOUEUR -1);
        } else {
            strncpy(nomDuJoueurQuiJoueMaintenant, nomJoueurRouge, MAX_NOM_JOUEUR -1);
        }
        nomDuJoueurQuiJoueMaintenant[MAX_NOM_JOUEUR - 1] = '\0';

        while (SDL_PollEvent(&e) != 0) {
            renduNecessaireThisFrame = true;
            actionEffectueeCeTour = true;

            if (e.type == SDL_QUIT) {
                quitterPartie = true;
                etatJeuActuel = ETAT_JEU_MENU;
                break;
            }
            if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) {
                if (etatJeuActuel == ETAT_JEU_SAUVEGARDER) {
                    etatJeuActuel = ETAT_JEU_EN_COURS;
                } else if (etatJeuActuel == ETAT_JEU_SAISIE_NOM_J1 || etatJeuActuel == ETAT_JEU_SAISIE_NOM_J2) {
                    if (SDL_IsTextInputActive()) SDL_StopTextInput();
                    quitterPartie = true;
                } else if (etatJeuActuel == ETAT_JEU_EN_COURS || etatJeuActuel == ETAT_JEU_CHOIX_PROMOTION) {
                     if (!modeIA || tourJoueurHumain) quitterPartie = true;
                }
            }

            if (etatJeuActuel == ETAT_JEU_SAISIE_NOM_J1 && !modeIA) { 
                bool saisieTerminee = false;
                if (gererSaisieTexteSDL(&e, saisieTexteBuffer, MAX_SAISIE_BUFFER, &saisieTerminee)) {
                    if (saisieTerminee) {
                        if (strlen(saisieTexteBuffer) > 0) {
                            strncpy(nomJoueurBleu, saisieTexteBuffer, MAX_NOM_JOUEUR - 1);
                        }
                        nomJoueurBleu[MAX_NOM_JOUEUR - 1] = '\0'; 
                        saisieTexteBuffer[0] = '\0';
                        etatJeuActuel = ETAT_JEU_SAISIE_NOM_J2;
                    }
                }
            } else if (etatJeuActuel == ETAT_JEU_SAISIE_NOM_J2 && !modeIA) { 
                bool saisieTerminee = false;
                if (gererSaisieTexteSDL(&e, saisieTexteBuffer, MAX_SAISIE_BUFFER, &saisieTerminee)) {
                    if (saisieTerminee) {
                        if (strlen(saisieTexteBuffer) > 0) {
                            strncpy(nomJoueurRouge, saisieTexteBuffer, MAX_NOM_JOUEUR - 1);
                        }
                        nomJoueurRouge[MAX_NOM_JOUEUR - 1] = '\0';
                        saisieTexteBuffer[0] = '\0';
                        SDL_StopTextInput();
                        etatJeuActuel = ETAT_JEU_EN_COURS;
                    }
                }
            } else if ((tourJoueurHumain || !modeIA) && (etatJeuActuel == ETAT_JEU_EN_COURS || etatJeuActuel == ETAT_JEU_CHOIX_PROMOTION || etatJeuActuel == ETAT_JEU_SAUVEGARDER)) {
                
                if (etatJeuActuel == ETAT_JEU_EN_COURS) {
                    if (e.type == SDL_MOUSEBUTTONDOWN) {
                        int sourisX, sourisY;
                        SDL_GetMouseState(&sourisX, &sourisY);
                        if (sourisX >= LARGEUR_PLATEAU) {
                            SDL_Rect boutonSauvegarderRect = {LARGEUR_PLATEAU + 20, HAUTEUR_FENETRE - 70, LARGEUR_PANNEAU_DROIT - 40, 50};
                            SDL_Point pointSouris = {sourisX, sourisY};
                            if (SDL_PointInRect(&pointSouris, &boutonSauvegarderRect)) {
                                etatJeuActuel = ETAT_JEU_SAUVEGARDER;
                            } else if (selectionX != -1) {
                                selectionX = -1; selectionY = -1; memset(coupsValides, 0, sizeof(coupsValides));
                            }
                        } else {
                            int plateauX = sourisY / TAILLE_CASE;
                            int plateauY = sourisX / TAILLE_CASE;
                            if (!estPositionValide(plateauX, plateauY)) {
                                if (selectionX != -1) {selectionX = -1; selectionY = -1; memset(coupsValides, 0, sizeof(coupsValides));}
                                continue;
                            }
                            if (selectionX == -1) {
                                if (etat.echiquier[plateauX][plateauY].symbole != ' ' && etat.echiquier[plateauX][plateauY].couleur == etat.tourDeJeu) {
                                    selectionX = plateauX; selectionY = plateauY;
                                    calculerCoupsValides(&etat, selectionX, selectionY, coupsValides);
                                }
                            } else {
                                if (plateauX == selectionX && plateauY == selectionY) {
                                    selectionX = -1; selectionY = -1; memset(coupsValides, 0, sizeof(coupsValides));
                                } else if (etat.echiquier[plateauX][plateauY].symbole != ' ' && etat.echiquier[plateauX][plateauY].couleur == etat.tourDeJeu) {
                                    selectionX = plateauX; selectionY = plateauY;
                                    calculerCoupsValides(&etat, selectionX, selectionY, coupsValides);
                                } else {
                                    PieceEchec pieceSelectionnee = etat.echiquier[selectionX][selectionY];
                                    bool necessitePromotion = (toupper(pieceSelectionnee.symbole) == 'P' &&
                                                              ((etat.tourDeJeu == COULEUR_BLEU && plateauX == 0) || 
                                                               (etat.tourDeJeu == COULEUR_ROUGE && plateauX == 7)));
                                    
                                    if (necessitePromotion) {
                                         EtatEchiquier etatTestPromo;
                                         if (appliquerCoupSimulation(&etatTestPromo, &etat, selectionX, selectionY, plateauX, plateauY, 'D')) {
                                            promoChoixX = plateauX; promoChoixY = plateauY;
                                            promoSelOriginalX = selectionX; promoSelOriginalY = selectionY;
                                            etatJeuActuel = ETAT_JEU_CHOIX_PROMOTION;
                                            selectionX = promoChoixX; selectionY = promoChoixY; memset(coupsValides, 0, sizeof(coupsValides));
                                         } else {
                                            selectionX = -1; selectionY = -1; memset(coupsValides, 0, sizeof(coupsValides));
                                         }
                                    } else {
                                        EtatEchiquier etatSuivant;
                                        if (appliquerCoupSimulation(&etatSuivant, &etat, selectionX, selectionY, plateauX, plateauY, ' ')) {
                                            memcpy(&etat, &etatSuivant, sizeof(EtatEchiquier));
                                            enregistrerEtat(&etat);
                                            
                                            rendreJeu(&etat, -1, -1, coupsValides, ETAT_JEU_EN_COURS, NULL, nomJoueurBleu, nomJoueurRouge);
                                            SDL_RenderPresent(gRendu);
                                            if(joueurPeutJouer(&etat) && !estMaterielInsuffisant(&etat) && etat.compteurDemiCoups < 100 && !verifierTripleRepetition(&etat)) SDL_Delay(50);


                                            verifierFinJeu(&etat, &etatJeuActuel, &quitterPartie, nomDuJoueurQuiJoueMaintenant);
                                            if (!quitterPartie && modeIA) {
                                                tourJoueurHumain = (etat.tourDeJeu == COULEUR_BLEU); 
                                                iaDoitJouer = (etat.tourDeJeu == COULEUR_ROUGE);    
                                            }
                                        }
                                        selectionX = -1; selectionY = -1; memset(coupsValides, 0, sizeof(coupsValides));
                                    }
                                }
                            }
                        }
                    }
                } else if (etatJeuActuel == ETAT_JEU_CHOIX_PROMOTION) {
                    char choix = gererClicPromotion(&e, promoChoixX, promoChoixY, etat.tourDeJeu);
                    if (choix != 0) {
                        if (choix != '\0') {
                            EtatEchiquier etatSuivant;
                            if (appliquerCoupSimulation(&etatSuivant, &etat, promoSelOriginalX, promoSelOriginalY, promoChoixX, promoChoixY, choix)) {
                                memcpy(&etat, &etatSuivant, sizeof(EtatEchiquier));
                                enregistrerEtat(&etat);

                                rendreJeu(&etat, -1, -1, coupsValides, ETAT_JEU_EN_COURS, NULL, nomJoueurBleu, nomJoueurRouge);
                                SDL_RenderPresent(gRendu);
                                if(joueurPeutJouer(&etat) && !estMaterielInsuffisant(&etat) && etat.compteurDemiCoups < 100 && !verifierTripleRepetition(&etat)) SDL_Delay(50);

                                verifierFinJeu(&etat, &etatJeuActuel, &quitterPartie, nomDuJoueurQuiJoueMaintenant);
                                if (!quitterPartie && modeIA) {
                                     tourJoueurHumain = (etat.tourDeJeu == COULEUR_BLEU); 
                                     iaDoitJouer = (etat.tourDeJeu == COULEUR_ROUGE);
                                }
                            }
                        } else {
                            quitterPartie = true;
                        }
                        etatJeuActuel = ETAT_JEU_EN_COURS;
                        selectionX = -1; selectionY = -1; memset(coupsValides, 0, sizeof(coupsValides));
                        promoChoixX = -1; promoChoixY = -1; promoSelOriginalX = -1; promoSelOriginalY = -1;
                    }
                } else if (etatJeuActuel == ETAT_JEU_SAUVEGARDER) {
                    if (e.type == SDL_MOUSEBUTTONDOWN) {
                        int sourisX, sourisY; SDL_GetMouseState(&sourisX, &sourisY); SDL_Point pS = {sourisX, sourisY};
                        SDL_Rect rFond = {LARGEUR_PLATEAU + 10, 20, LARGEUR_PANNEAU_DROIT - 20, HAUTEUR_FENETRE - 40 - 70 - 20};
                        int lBtn = rFond.w - 30, hBtn = 38, espace = 8;
                        int hTitreFont = 0; if (gPolicePetite) hTitreFont = TTF_FontHeight(gPolicePetite);
                        int yDebBtn = rFond.y + 15 + hTitreFont + 15;
                        int slotChoisi = -1;
                        for (int i = 0; i < NB_EMPLACEMENTS_SAUVEGARDE; ++i) {
                            SDL_Rect btnSlot = {rFond.x + (rFond.w - lBtn) / 2, yDebBtn + i * (hBtn + espace), lBtn, hBtn};
                            if (SDL_PointInRect(&pS, &btnSlot)) { slotChoisi = i + 1; break; }
                        }
                        SDL_Rect btnAnnuler = {rFond.x + (rFond.w - lBtn) / 2, yDebBtn + NB_EMPLACEMENTS_SAUVEGARDE * (hBtn + espace), lBtn, hBtn};
                        if (SDL_PointInRect(&pS, &btnAnnuler)) {
                            etatJeuActuel = ETAT_JEU_EN_COURS;
                        } else if (slotChoisi != -1) {
                            char nomSaveDef[MAX_NOM_SAUVEGARDE];
                            int maxNameLen = (sizeof(nomSaveDef) - strlen(" vs ") - 1) / 2;
                            if (maxNameLen < 1) maxNameLen = 1;
                            snprintf(nomSaveDef, sizeof(nomSaveDef), "%.*s vs %.*s",
                                     maxNameLen, nomJoueurBleu,
                                     maxNameLen, nomJoueurRouge);

                            if (sauvegarderPartie(slotChoisi, &etat, nomSaveDef, modeIA ? 1 : 0)) {
                                char m[100]; snprintf(m, sizeof(m), "Partie sauvegardée (slot %d)", slotChoisi); afficherMessageTemporaire(m, 2000);
                            } else {
                                afficherMessageTemporaire("Erreur sauvegarde", 2000);
                            }
                            etatJeuActuel = ETAT_JEU_MESSAGE_TEMPORAIRE;
                        }
                    }
                }
            }
        }

        if (quitterPartie && etatJeuActuel != ETAT_JEU_MENU) {
            break;
        }

        if (finMessageTemp > 0 && SDL_GetTicks() >= finMessageTemp) {
            finMessageTemp = 0; messageTemp[0] = '\0';
            if (etatJeuActuel == ETAT_JEU_MESSAGE_TEMPORAIRE) { etatJeuActuel = ETAT_JEU_EN_COURS; renduNecessaireThisFrame = true; }
        }
        
        if (modeIA && iaDoitJouer && !quitterPartie) {
            actionEffectueeCeTour = true;
            char nomIAQuiJoue[MAX_NOM_JOUEUR];
            strncpy(nomIAQuiJoue, nomJoueurRouge, MAX_NOM_JOUEUR -1);
            nomIAQuiJoue[MAX_NOM_JOUEUR -1] = '\0';
            
            rendreJeu(&etat, selectionX, selectionY, coupsValides, ETAT_JEU_EN_COURS, "IA réfléchit...", nomJoueurBleu, nomJoueurRouge);
            SDL_RenderPresent(gRendu);

            CoupPossible coupIA = tourIA(&etat); 
            iaDoitJouer = false;
            if (coupIA.x1 == -1) {
                rendreJeu(&etat, -1, -1, coupsValides, ETAT_JEU_EN_COURS, NULL, nomJoueurBleu, nomJoueurRouge);
                SDL_RenderPresent(gRendu);
                if(joueurPeutJouer(&etat) && !estMaterielInsuffisant(&etat) && etat.compteurDemiCoups < 100 && !verifierTripleRepetition(&etat)) SDL_Delay(50);

                verifierFinJeu(&etat, &etatJeuActuel, &quitterPartie, nomIAQuiJoue); 
                 if (!quitterPartie) {
                    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Erreur IA", "L'IA n'a pas pu déterminer de coup.", gFenetre);
                    quitterPartie = true;
                 }
            } else {
                EtatEchiquier etatSuivanteIA;
                if (appliquerCoupSimulation(&etatSuivanteIA, &etat, coupIA.x1, coupIA.y1, coupIA.x2, coupIA.y2, coupIA.promotion)) {
                    memcpy(&etat, &etatSuivanteIA, sizeof(EtatEchiquier)); 
                    enregistrerEtat(&etat);

                    rendreJeu(&etat, -1, -1, coupsValides, ETAT_JEU_EN_COURS, NULL, nomJoueurBleu, nomJoueurRouge);
                    SDL_RenderPresent(gRendu);
                    if(joueurPeutJouer(&etat) && !estMaterielInsuffisant(&etat) && etat.compteurDemiCoups < 100 && !verifierTripleRepetition(&etat)) SDL_Delay(50);
                    
                    verifierFinJeu(&etat, &etatJeuActuel, &quitterPartie, nomIAQuiJoue); 
                    if (!quitterPartie) tourJoueurHumain = true; 
                } else {
                    fprintf(stderr, "ERREUR CRITIQUE IA: Coup invalide généré (%d,%d)->(%d,%d) promo %c\n", coupIA.x1, coupIA.y1, coupIA.x2, coupIA.y2, coupIA.promotion == ' ' ? '-' : coupIA.promotion);
                    quitterPartie = true;
                }
            }
            renduNecessaireThisFrame = true;
        }

        if (!actionEffectueeCeTour && etatJeuActuel == ETAT_JEU_EN_COURS) {
             renduNecessaireThisFrame = true;
        }
        
        const char* nomAfficheBleuFinal = (etatJeuActuel == ETAT_JEU_SAISIE_NOM_J1 && !modeIA && strlen(saisieTexteBuffer) > 0) ? saisieTexteBuffer : nomJoueurBleu;
        const char* nomAfficheRougeFinal = (etatJeuActuel == ETAT_JEU_SAISIE_NOM_J2 && !modeIA && strlen(saisieTexteBuffer) > 0) ? saisieTexteBuffer : nomJoueurRouge;

        if (renduNecessaireThisFrame || etatJeuActuel == ETAT_JEU_EN_COURS || etatJeuActuel == ETAT_JEU_MESSAGE_TEMPORAIRE) {
            if (etatJeuActuel == ETAT_JEU_SAISIE_NOM_J1 && !modeIA) {
                rendreSaisieTexte("Nom Joueur Blancs (Entrée pour valider):", saisieTexteBuffer, "Saisie Nom Joueur Blancs");
            } else if (etatJeuActuel == ETAT_JEU_SAISIE_NOM_J2 && !modeIA) {
                rendreSaisieTexte("Nom Joueur Noirs (Entrée pour valider):", saisieTexteBuffer, "Saisie Nom Joueur Noirs");
            } else if (!quitterPartie) {
                const char* msgPanneau = (etatJeuActuel == ETAT_JEU_MESSAGE_TEMPORAIRE) ? messageTemp : NULL;
                if (modeIA && iaDoitJouer && etatJeuActuel == ETAT_JEU_EN_COURS && !stopRecherche) msgPanneau = "IA réfléchit...";
                 rendreJeu(&etat, selectionX, selectionY, coupsValides, etatJeuActuel, msgPanneau, nomAfficheBleuFinal, nomAfficheRougeFinal);
            } else if (etatJeuActuel == ETAT_JEU_MENU) { 
            } else { 
                 rendreJeu(&etat, -1, -1, coupsValides, ETAT_JEU_FIN_PARTIE, NULL, nomAfficheBleuFinal, nomAfficheRougeFinal);
            }
            SDL_RenderPresent(gRendu);
        }

        Uint32 finTicks = SDL_GetTicks();
        Uint32 delai = finTicks - debutTicks;
        Uint32 tempsAttente = (1000 / 60);
        if (delai < tempsAttente) {
            SDL_Delay(tempsAttente - delai);
        }
    }

    if (!modeIA && (etatJeuActuel == ETAT_JEU_SAISIE_NOM_J1 || etatJeuActuel == ETAT_JEU_SAISIE_NOM_J2)) {
        if (SDL_IsTextInputActive()) SDL_StopTextInput();
    }
}

void partieJoueurContreJoueurSDL(EtatEchiquier* etatInitial) {
    lancerPartieSDL(etatInitial, false);
}

void partieJoueurContreIASDL(EtatEchiquier* etatInitial) {
    lancerPartieSDL(etatInitial, true);
}

int main(int argc, char* args[]) {
    (void)argc; (void)args;
    srand(time(NULL));
    initialiserZobrist();
    if (!initSDL()) return 1;
    if (!chargerMedias()) { fermerSDL(); return 1; }
    calculerHauteurRegles();
    memset(tableTT, 0, sizeof(tableTT));
    EtatJeu etatActuel = ETAT_JEU_MENU;
    bool quitterProgramme = false; SDL_Event e;
    bool slots_existants[NB_EMPLACEMENTS_SAUVEGARDE];
    char noms_sauvegardes[NB_EMPLACEMENTS_SAUVEGARDE][MAX_NOM_SAUVEGARDE];

    while (!quitterProgramme) {
        Uint32 debutTicks = SDL_GetTicks(); bool renduNecessaire = true; bool actionEffectueeCeTour = false;

        while (SDL_PollEvent(&e) != 0) {
            renduNecessaire = true; actionEffectueeCeTour = true;
            if (e.type == SDL_QUIT) { quitterProgramme = true; break; }
            if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) {
                if (etatActuel == ETAT_JEU_AFFICHER_REGLES || etatActuel == ETAT_JEU_MENU_CHARGER) {
                    etatActuel = ETAT_JEU_MENU;
                    gScrollOffsetY = 0;
                } else if (etatActuel == ETAT_JEU_MENU_CHARGER_OPTIONS || etatActuel == ETAT_JEU_MENU_CHARGER_RENOMMER || etatActuel == ETAT_JEU_MENU_CHARGER_CONFIRM_DELETE) {
                    etatActuel = ETAT_JEU_MENU_CHARGER;
                    if (SDL_IsTextInputActive()) SDL_StopTextInput();
                }
            }

            if (etatActuel == ETAT_JEU_MENU) {
                int hTitre = 0;
                if (gPoliceGrande) { TTF_SizeText(gPoliceGrande, "Jeu d'Échecs", NULL, &hTitre); }
                int nbBtnCurrent = 5;
                int hBtn = HAUTEUR_FENETRE / 14.5; if(hBtn < 40) hBtn = 40; if(hBtn > 60) hBtn = 60;
                int espace = HAUTEUR_FENETRE / 44.0; if(espace < 12) espace = 12; if(espace > 22) espace = 22;
                int lBtn = LARGEUR_FENETRE / 2.2; if (lBtn < 280) lBtn = 280;
                int xBtn = (LARGEUR_FENETRE - lBtn) / 2;
                int yDeb = HAUTEUR_FENETRE / 7 + hTitre + HAUTEUR_FENETRE / 13.3;
                SDL_Rect btns[] = {
                    {xBtn, yDeb, lBtn, hBtn}, {xBtn, yDeb + (hBtn + espace), lBtn, hBtn},
                    {xBtn, yDeb + 2 * (hBtn + espace), lBtn, hBtn}, {xBtn, yDeb + 3 * (hBtn + espace), lBtn, hBtn},
                    {xBtn, yDeb + 4 * (hBtn + espace), lBtn, hBtn}
                };
                if (e.type == SDL_MOUSEBUTTONDOWN) {
                    int sX, sY; SDL_GetMouseState(&sX, &sY); SDL_Point pS = {sX, sY};
                    for (int i = 0; i < nbBtnCurrent; ++i) {
                        if (SDL_PointInRect(&pS, &btns[i])) {
                            if (i == 0) { partieJoueurContreJoueurSDL(NULL); etatActuel = ETAT_JEU_MENU; }
                            else if (i == 1) { partieJoueurContreIASDL(NULL); etatActuel = ETAT_JEU_MENU; }
                            else if (i == 2) { etatActuel = ETAT_JEU_MENU_CHARGER; }
                            else if (i == 3) { etatActuel = ETAT_JEU_AFFICHER_REGLES; }
                            else if (i == 4) { quitterProgramme = true; }
                            break;
                        }
                    }
                }
            } else if (etatActuel == ETAT_JEU_AFFICHER_REGLES) {
                if (e.type == SDL_MOUSEWHEEL) {
                    if (e.wheel.y > 0) gScrollOffsetY -= SCROLL_SPEED * HAUTEUR_FENETRE / 800; else if (e.wheel.y < 0) gScrollOffsetY += SCROLL_SPEED * HAUTEUR_FENETRE / 800;
                } else if (e.type == SDL_KEYDOWN) {
                    if (e.key.keysym.sym == SDLK_UP) gScrollOffsetY -= SCROLL_SPEED * 2 * HAUTEUR_FENETRE / 800;
                    else if (e.key.keysym.sym == SDLK_DOWN) gScrollOffsetY += SCROLL_SPEED * 2 * HAUTEUR_FENETRE / 800;
                } else if (e.type == SDL_MOUSEBUTTONDOWN) {
                    gScrollOffsetY = 0; etatActuel = ETAT_JEU_MENU;
                }
                int hVis = HAUTEUR_FENETRE - 100 * HAUTEUR_FENETRE / 800; int maxScroll = gHauteurTotaleRegles - hVis;
                if (maxScroll < 0) maxScroll = 0;
                if (gScrollOffsetY < 0) gScrollOffsetY = 0;
                if (gScrollOffsetY > maxScroll) gScrollOffsetY = maxScroll;
            } else if (etatActuel == ETAT_JEU_MENU_CHARGER) {
                int lBtn = LARGEUR_FENETRE / 1.8; if (lBtn < 350) lBtn = 350;
                int hTitre = 0; if (gPoliceGrande) TTF_SizeText(gPoliceGrande, "C", NULL, &hTitre);
                int hBtn = HAUTEUR_FENETRE / 16.0; if(hBtn < 40) hBtn = 40; if(hBtn > 55) hBtn = 55;
                int espace = HAUTEUR_FENETRE / 53.0; if(espace < 10) espace = 10; if(espace > 18) espace = 18;
                int yDeb = HAUTEUR_FENETRE / 8 + hTitre + HAUTEUR_FENETRE / 16.0;
                SDL_Rect btnRetour = {(LARGEUR_FENETRE - lBtn) / 2, yDeb + NB_EMPLACEMENTS_SAUVEGARDE * (hBtn + espace) + espace, lBtn, hBtn};
                if (e.type == SDL_MOUSEBUTTONDOWN) {
                    int sX, sY; SDL_GetMouseState(&sX, &sY); SDL_Point pS = {sX, sY}; int slotClk = -1;
                    for (int i = 0; i < NB_EMPLACEMENTS_SAUVEGARDE; ++i) {
                        SDL_Rect btnSlot = {(LARGEUR_FENETRE - lBtn) / 2, yDeb + i * (hBtn + espace), lBtn, hBtn};
                        if (SDL_PointInRect(&pS, &btnSlot)) { slotClk = i; break; }
                    }
                    if (slotClk != -1 && slots_existants[slotClk]) { slotActifPourOptions = slotClk; etatActuel = ETAT_JEU_MENU_CHARGER_OPTIONS; }
                    else if (SDL_PointInRect(&pS, &btnRetour)) etatActuel = ETAT_JEU_MENU;
                }
            } else if (etatActuel == ETAT_JEU_MENU_CHARGER_OPTIONS) {
                if (e.type == SDL_MOUSEBUTTONDOWN && slotActifPourOptions != -1) {
                    int sX, sY; SDL_GetMouseState(&sX, &sY); SDL_Point pS = {sX, sY};
                    SDL_Rect fondOpt = {LARGEUR_FENETRE / 4, HAUTEUR_FENETRE / 4, LARGEUR_FENETRE / 2, HAUTEUR_FENETRE / 1.8};
                    if(fondOpt.w < 380) fondOpt.w=380;
                    if(fondOpt.x + fondOpt.w > LARGEUR_FENETRE - 20) fondOpt.x = (LARGEUR_FENETRE - fondOpt.w)/2;
                    if(fondOpt.h < 340) fondOpt.h=340;
                    if(fondOpt.y + fondOpt.h > HAUTEUR_FENETRE - 20) fondOpt.y = (HAUTEUR_FENETRE - fondOpt.h)/2;

                    int hBtn = fondOpt.h * 0.13; if(hBtn < 40) hBtn=40; if(hBtn > 55) hBtn=55;
                    int espace = fondOpt.h * 0.04; if(espace < 10) espace=10; if(espace > 18) espace = 18;
                    int lBtn = fondOpt.w * 0.8; if (lBtn < 220) lBtn = 220;

                    int hTitreFont = 0; if (gPolice) TTF_SizeText(gPolice, "Slot X:", NULL, &hTitreFont);
                    int yDebOpts = fondOpt.y + fondOpt.h * 0.08 + hTitreFont + fondOpt.h * 0.1;

                    SDL_Rect btnOpts[] = {
                        {fondOpt.x + (fondOpt.w - lBtn) / 2, yDebOpts, lBtn, hBtn},
                        {fondOpt.x + (fondOpt.w - lBtn) / 2, yDebOpts + (hBtn + espace), lBtn, hBtn},
                        {fondOpt.x + (fondOpt.w - lBtn) / 2, yDebOpts + 2 * (hBtn + espace), lBtn, hBtn},
                        {fondOpt.x + (fondOpt.w - lBtn) / 2, yDebOpts + 3 * (hBtn + espace), lBtn, hBtn}
                    };
                    if (SDL_PointInRect(&pS, &btnOpts[0])) {
                        SauvegardePartie sC;
                        if (chargerPartie(slotActifPourOptions + 1, &sC)) {
                            if (sC.gameMode == 0) partieJoueurContreJoueurSDL(&sC.etat);
                            else partieJoueurContreIASDL(&sC.etat);
                            etatActuel = ETAT_JEU_MENU;
                        } else { afficherMessageTemporaire("Erreur chargement", 2000); etatActuel = ETAT_JEU_MESSAGE_TEMPORAIRE; }
                        slotActifPourOptions = -1;
                    } else if (SDL_PointInRect(&pS, &btnOpts[1])) {
                        saisieTexteBuffer[0] = '\0'; strncpy(saisieTexteBuffer, noms_sauvegardes[slotActifPourOptions], MAX_SAISIE_BUFFER - 1);
                        saisieTexteBuffer[MAX_SAISIE_BUFFER-1] = '\0';
                        SDL_StartTextInput(); etatActuel = ETAT_JEU_MENU_CHARGER_RENOMMER;
                    } else if (SDL_PointInRect(&pS, &btnOpts[2])) {
                        etatActuel = ETAT_JEU_MENU_CHARGER_CONFIRM_DELETE;
                    } else if (SDL_PointInRect(&pS, &btnOpts[3])) {
                        etatActuel = ETAT_JEU_MENU_CHARGER; slotActifPourOptions = -1;
                    }
                }
            } else if (etatActuel == ETAT_JEU_MENU_CHARGER_RENOMMER) {
                bool saisieTerminee = false;
                if (gererSaisieTexteSDL(&e, saisieTexteBuffer, MAX_SAISIE_BUFFER, &saisieTerminee)) {
                    if (saisieTerminee && slotActifPourOptions != -1) {
                        if (strlen(saisieTexteBuffer) > 0) {
                            if (renommerSauvegarde(slotActifPourOptions + 1, saisieTexteBuffer)) afficherMessageTemporaire("Renommage réussi", 1500);
                            else afficherMessageTemporaire("Erreur renommage", 1500);
                        } else afficherMessageTemporaire("Nom vide annulé", 1500);
                        SDL_StopTextInput(); etatActuel = ETAT_JEU_MESSAGE_TEMPORAIRE; slotActifPourOptions = -1;
                    }
                }
            }
        }

        if (quitterProgramme) break;

        if (etatActuel == ETAT_JEU_MENU_CHARGER_CONFIRM_DELETE && slotActifPourOptions != -1) {
            renduNecessaire = true; actionEffectueeCeTour = true;
            const SDL_MessageBoxButtonData btnsConf[] = {{0, 0, "Oui"}, {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT | SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 1, "Non"}};
            char msgConf[100]; snprintf(msgConf, sizeof(msgConf), "Supprimer Slot %d: %s?", slotActifPourOptions + 1, noms_sauvegardes[slotActifPourOptions]);
            const SDL_MessageBoxData msgBoxData = {SDL_MESSAGEBOX_WARNING, NULL, "Confirmation Suppression", msgConf, SDL_arraysize(btnsConf), btnsConf, NULL};
            int btnId;
            if (SDL_ShowMessageBox(&msgBoxData, &btnId) < 0) {etatActuel = ETAT_JEU_MENU_CHARGER_OPTIONS;}
            else {
                if (btnId == 0) {
                    if (supprimerSauvegarde(slotActifPourOptions + 1)) afficherMessageTemporaire("Sauvegarde supprimée", 1500);
                    else afficherMessageTemporaire("Erreur suppression", 1500);
                    etatActuel = ETAT_JEU_MESSAGE_TEMPORAIRE;
                } else {etatActuel = ETAT_JEU_MENU_CHARGER_OPTIONS;}
            }
            slotActifPourOptions = -1;
        }

        if (finMessageTemp > 0 && SDL_GetTicks() >= finMessageTemp) {
            finMessageTemp = 0; messageTemp[0] = '\0';
            if (etatActuel == ETAT_JEU_MESSAGE_TEMPORAIRE) { etatActuel = ETAT_JEU_MENU_CHARGER; renduNecessaire = true; }
        }

        if (!actionEffectueeCeTour && (etatActuel == ETAT_JEU_EN_COURS)) {
             renduNecessaire = true;
        }

        if (renduNecessaire) {
            if (etatActuel == ETAT_JEU_MENU) {
                rendreMenuPrincipal();
            } else if (etatActuel == ETAT_JEU_AFFICHER_REGLES) {
                rendreRegles();
            } else if (etatActuel == ETAT_JEU_MENU_CHARGER || etatActuel == ETAT_JEU_MESSAGE_TEMPORAIRE) {
                for (int i = 0; i < NB_EMPLACEMENTS_SAUVEGARDE; ++i) {
                    slots_existants[i] = obtenirNomSauvegarde(i + 1, noms_sauvegardes[i], MAX_NOM_SAUVEGARDE);
                }
                rendreMenuCharger(slots_existants, noms_sauvegardes);
                if (etatActuel == ETAT_JEU_MESSAGE_TEMPORAIRE && strlen(messageTemp) > 0) {
                    SDL_Color col = {220, 220, 100, 255}; SDL_Texture* texMsg = creerTextureTexte(messageTemp, col, gPolice);
                    if (texMsg) {
                        int l, h; SDL_QueryTexture(texMsg, NULL, NULL, &l, &h);
                        SDL_Rect rFondMsg = {(LARGEUR_FENETRE - l - 20) / 2, HAUTEUR_FENETRE - h - 45, l + 20, h + 10};
                        SDL_SetRenderDrawBlendMode(gRendu, SDL_BLENDMODE_BLEND); SDL_SetRenderDrawColor(gRendu, 30, 30, 40, 230); SDL_RenderFillRect(gRendu, &rFondMsg);
                        SDL_Rect rMsg = {(LARGEUR_FENETRE - l) / 2, HAUTEUR_FENETRE -h - 40, l, h}; SDL_RenderCopy(gRendu, texMsg, NULL, &rMsg);
                        SDL_DestroyTexture(texMsg); SDL_SetRenderDrawBlendMode(gRendu, SDL_BLENDMODE_NONE);
                    }
                }
            } else if (etatActuel == ETAT_JEU_MENU_CHARGER_OPTIONS && slotActifPourOptions != -1) {
                for (int i = 0; i < NB_EMPLACEMENTS_SAUVEGARDE; ++i) {
                    slots_existants[i] = obtenirNomSauvegarde(i + 1, noms_sauvegardes[i], MAX_NOM_SAUVEGARDE);
                }
                rendreMenuCharger(slots_existants, noms_sauvegardes);
                rendreMenuOptionsCharger(slotActifPourOptions + 1, noms_sauvegardes[slotActifPourOptions]);
            } else if (etatActuel == ETAT_JEU_MENU_CHARGER_RENOMMER) {
                 for (int i = 0; i < NB_EMPLACEMENTS_SAUVEGARDE; ++i) {
                     slots_existants[i] = obtenirNomSauvegarde(i + 1, noms_sauvegardes[i], MAX_NOM_SAUVEGARDE);
                 }
                 rendreMenuCharger(slots_existants, noms_sauvegardes);
                 if(slotActifPourOptions != -1) {
                    rendreMenuOptionsCharger(slotActifPourOptions+1, noms_sauvegardes[slotActifPourOptions]);
                 }
                 rendreSaisieTexte("Nouveau nom:", saisieTexteBuffer, "Renommer Sauvegarde");
            }
            SDL_RenderPresent(gRendu);
        }
        Uint32 finTicks = SDL_GetTicks(); Uint32 delai = finTicks - debutTicks;
        Uint32 tAttente = (1000 / 60); if (delai < tAttente) SDL_Delay(tAttente - delai);
    }
    fermerSDL();
    return 0;
}