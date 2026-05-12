#include "graphics.h"
#include "chess_logic.h"
#include "save_load.h"
#include "constants.h"
#include "types.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <math.h>

static const char* CHEMIN_IMG_PIECES[2][6] = {
    {"assets/wp.png", "assets/wn.png", "assets/wb.png", "assets/wr.png", "assets/wq.png", "assets/wk.png"},
    {"assets/bp.png", "assets/bn.png", "assets/bb.png", "assets/br.png", "assets/bq.png", "assets/bk.png"}
};

SDL_Window* gFenetre = NULL;
SDL_Renderer* gRendu = NULL;
SDL_Texture* gTexturesPieces[2][6] = {{NULL}};
SDL_Texture* gTextureSurlignage = NULL;
SDL_Texture* gTextureSurlignageDernierCoup = NULL;
SDL_Texture* gTextureCoupValideCercle = NULL;
SDL_Texture* gTextureSurlignageEchec = NULL;
TTF_Font* gPolice = NULL;
TTF_Font* gPolicePetite = NULL;
TTF_Font* gPoliceGrande = NULL;

const char* lignesRegles[] = {
    "Règles du jeu d'Échecs", "-----------------------", "",
    "But du jeu:", "  Mettre le Roi adverse en 'Échec et Mat'.", "",
    "Déplacement des pièces:", "", "  Le Roi (R):",
    "    - Se déplace d'une seule case dans n'importe quelle direction.",
    "    - Ne peut pas se déplacer sur une case attaquée.",
    "    - Roque: Voir 'Coups Spéciaux'.", "",
    "  La Dame (D):", "    - Se déplace sur cases libres horizontalement, verticalement ou diagonalement.", "",
    "  La Tour (T):", "    - Se déplace sur cases libres horizontalement ou verticalement.",
    "    - Participe au Roque.", "",
    "  Le Fou (F):", "    - Se déplace sur cases libres diagonalement.", "",
    "  Le Cavalier (C):", "    - Se déplace en 'L': 2 cases direction ortho. puis 1 perpendiculairement.",
    "    - Peut 'sauter' par-dessus d'autres pièces.", "", "  Le Pion (P):",
    "    - Avance d'une case devant (ou deux au premier coup).",
    "    - Capture en diagonale avant.", "    - Promotion: Voir 'Coups Spéciaux'.",
    "    - Prise en passant: Voir 'Coups Spéciaux'.", "",
    "Coups Spéciaux:", "", "  Promotion:",
    "    - Pion atteignant la dernière rangée adverse est remplacé (Dame/Tour/Fou/Cavalier).","",
    "  Prise en Passant:", "    - Capture spéciale d'un pion ayant avancé de deux cases.","",
    "  Roque:", "    - Mouvement Roi + Tour sous conditions (pas bougé, cases libres, pas en échec).","",
    "Fin de partie:", "", "  Échec et Mat: Roi attaqué sans issue légale -> défaite.",
    "  Pat: Pas de coup légal mais Roi non en échec -> Nulle.",
    "  Autres Nulles: Accord mutuel, Triple répétition, 50 coups sans pion/capture, Matériel insuffisant.", "",
    "-----------------------", "Scroll: Molette/Flèches | Retour: Clic/Échap", "-----------------------",
    "", "Créé par Loïc PORTOIS, Abel MARQUET et Baptiste GUILBERT"
};

const int gNbLignesRegles = sizeof(lignesRegles) / sizeof(lignesRegles[0]);
int gHauteurLigneRegles = 0;
int gHauteurTotaleRegles = 0;
int gScrollOffsetY = 0;

SDL_Color COULEUR_FOND_FENETRE_SOMBRE = {35, 39, 42, 255};
SDL_Color COULEUR_ELEMENT_FOND_SOMBRE = {44, 47, 51, 255};
SDL_Color COULEUR_ELEMENT_CONTOUR_SOMBRE = {54, 57, 63, 255};
SDL_Color COULEUR_TEXTE_CLAIR = {220, 221, 222, 255};
SDL_Color COULEUR_TEXTE_NOIR = {20, 20, 20, 255};
SDL_Color COULEUR_TEXTE_BLANC = {255, 255, 255, 255};
SDL_Color COULEUR_TEXTE_GRIS = {185, 187, 190, 255};
SDL_Color COULEUR_ACCENT_BLEU_CLAIR = {114, 137, 218, 255};
SDL_Color COULEUR_ACCENT_BLEU_FONCE = {84, 107, 188, 255};
SDL_Color COULEUR_ACCENT_ROUGE = {194, 68, 68, 255};
SDL_Color COULEUR_ACCENT_ROUGE_FONCE = {164, 48, 48, 255};
SDL_Color COULEUR_CASE_CLAIRE_SOMBRE = {125, 135, 145, 255};
SDL_Color COULEUR_CASE_FONCEE_SOMBRE = {54, 57, 63, 255};
SDL_Color COULEUR_SURLIGNAGE_SELECTION = {100, 180, 220, 90};
SDL_Color COULEUR_SURLIGNAGE_DERNIER_COUP = {200, 200, 100, 90};
SDL_Color COULEUR_CERCLE_COUP_VALIDE = {230, 230, 230, 80};
SDL_Color COULEUR_SURLIGNAGE_ECHEC = {220, 70, 70, 100};

static int obtenirIndexTexturePiece(char symbole);
static SDL_Texture* chargerTexture(const char* chemin);
static SDL_Texture* creerTextureSurlignageCarre(SDL_Color couleur);
static SDL_Texture* creerTextureCercle(int rayon, SDL_Color couleur);
static void dessinerBouton(const char* texte, SDL_Rect rect, SDL_Color bg, SDL_Color border, SDL_Color txtCol, TTF_Font* police);

static int obtenirIndexTexturePiece(char symbole) {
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

static SDL_Texture* chargerTexture(const char* chemin) {
    SDL_Texture* nouvelleTexture = NULL;
    SDL_Surface* surfaceChargee = IMG_Load(chemin);
    if (!surfaceChargee) {
        fprintf(stderr, "IMG_Load %s: %s\n", chemin, IMG_GetError());
        return NULL;
    }
    nouvelleTexture = SDL_CreateTextureFromSurface(gRendu, surfaceChargee);
    if (!nouvelleTexture) {
        fprintf(stderr, "CreateTextureFromSurface %s: %s\n", chemin, SDL_GetError());
    }
    SDL_FreeSurface(surfaceChargee);
    return nouvelleTexture;
}

static SDL_Texture* creerTextureSurlignageCarre(SDL_Color couleur) {
    SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormat(0, TAILLE_CASE, TAILLE_CASE, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!surface) {
        return NULL;
    }
    SDL_FillRect(surface, NULL, SDL_MapRGBA(surface->format, couleur.r, couleur.g, couleur.b, couleur.a));
    SDL_Texture* texture = SDL_CreateTextureFromSurface(gRendu, surface);
    if (texture) {
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    }
    SDL_FreeSurface(surface);
    return texture;
}

static SDL_Texture* creerTextureCercle(int rayon, SDL_Color couleur) {
    int diametre = rayon * 2;
    if (diametre <= 0) {
        diametre = 1;
    }
    SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormat(0, diametre, diametre, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!surface) {
        return NULL;
    }
    SDL_SetSurfaceBlendMode(surface, SDL_BLENDMODE_NONE);
    SDL_FillRect(surface, NULL, SDL_MapRGBA(surface->format, 0, 0, 0, 0));
    for (int y = 0; y < diametre; ++y) {
        for (int x = 0; x < diametre; ++x) {
            int dx_c = x - rayon;
            int dy_c = y - rayon;
            if (dx_c * dx_c + dy_c * dy_c <= rayon * rayon) {
                ((Uint32*)surface->pixels)[y * (surface->pitch / sizeof(Uint32)) + x] = SDL_MapRGBA(surface->format, couleur.r, couleur.g, couleur.b, couleur.a);
            }
        }
    }
    SDL_Texture* texture = SDL_CreateTextureFromSurface(gRendu, surface);
    if (texture) {
        SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_BLEND);
    }
    SDL_FreeSurface(surface);
    return texture;
}

bool initSDL() {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) < 0) {
        return false;
    }
    gFenetre = SDL_CreateWindow(TITRE_FENETRE, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, LARGEUR_FENETRE, HAUTEUR_FENETRE, SDL_WINDOW_SHOWN);
    if (!gFenetre) {
        SDL_Quit();
        return false;
    }
    gRendu = SDL_CreateRenderer(gFenetre, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!gRendu) {
        SDL_DestroyWindow(gFenetre);
        SDL_Quit();
        return false;
    }
    if (!(IMG_Init(IMG_INIT_PNG) & IMG_INIT_PNG)) {
        SDL_DestroyRenderer(gRendu);
        SDL_DestroyWindow(gFenetre);
        SDL_Quit();
        return false;
    }
    if (TTF_Init() == -1) {
        IMG_Quit();
        SDL_DestroyRenderer(gRendu);
        SDL_DestroyWindow(gFenetre);
        SDL_Quit();
        return false;
    }
    return true;
}

bool chargerMedias() {
    for (int couleur = 0; couleur < 2; ++couleur) {
        for (int type = 0; type < 6; ++type) {
            gTexturesPieces[couleur][type] = chargerTexture(CHEMIN_IMG_PIECES[couleur][type]);
            if (!gTexturesPieces[couleur][type]) {
                return false;
            }
        }
    }

    gTextureSurlignage = creerTextureSurlignageCarre(COULEUR_SURLIGNAGE_SELECTION);
    if (!gTextureSurlignage) return false;

    gTextureSurlignageDernierCoup = creerTextureSurlignageCarre(COULEUR_SURLIGNAGE_DERNIER_COUP);
    if (!gTextureSurlignageDernierCoup) return false;

    gTextureCoupValideCercle = creerTextureCercle(TAILLE_CASE / 6, COULEUR_CERCLE_COUP_VALIDE);
    if (!gTextureCoupValideCercle) return false;

    gTextureSurlignageEchec = creerTextureSurlignageCarre(COULEUR_SURLIGNAGE_ECHEC);
    if (!gTextureSurlignageEchec) return false;

    gPoliceGrande = TTF_OpenFont(CHEMIN_POLICE, 40 * HAUTEUR_FENETRE / 800);
    if (!gPoliceGrande) {
        fprintf(stderr, "TTF_OpenFont gPoliceGrande: %s\n", TTF_GetError());
        return false;
    }
    gPolice = TTF_OpenFont(CHEMIN_POLICE, 22 * HAUTEUR_FENETRE / 800);
    if (!gPolice) {
        fprintf(stderr, "TTF_OpenFont gPolice: %s\n", TTF_GetError());
        return false;
    }
    gPolicePetite = TTF_OpenFont(CHEMIN_POLICE, 15 * HAUTEUR_FENETRE / 800);
    if (!gPolicePetite) {
        fprintf(stderr, "TTF_OpenFont gPolicePetite: %s\n", TTF_GetError());
        return false;
    }
    return true;
}

void fermerSDL() {
    for (int c = 0; c < 2; ++c) {
        for (int t = 0; t < 6; ++t) {
            if (gTexturesPieces[c][t]) {
                SDL_DestroyTexture(gTexturesPieces[c][t]);
                gTexturesPieces[c][t] = NULL;
            }
        }
    }
    if (gTextureSurlignage) { SDL_DestroyTexture(gTextureSurlignage); gTextureSurlignage = NULL; }
    if (gTextureSurlignageDernierCoup) { SDL_DestroyTexture(gTextureSurlignageDernierCoup); gTextureSurlignageDernierCoup = NULL; }
    if (gTextureCoupValideCercle) { SDL_DestroyTexture(gTextureCoupValideCercle); gTextureCoupValideCercle = NULL; }
    if (gTextureSurlignageEchec) { SDL_DestroyTexture(gTextureSurlignageEchec); gTextureSurlignageEchec = NULL; }

    if (gPoliceGrande) { TTF_CloseFont(gPoliceGrande); gPoliceGrande = NULL; }
    if (gPolice) { TTF_CloseFont(gPolice); gPolice = NULL; }
    if (gPolicePetite) { TTF_CloseFont(gPolicePetite); gPolicePetite = NULL; }

    if (gRendu) { SDL_DestroyRenderer(gRendu); gRendu = NULL; }
    if (gFenetre) { SDL_DestroyWindow(gFenetre); gFenetre = NULL; }

    TTF_Quit();
    IMG_Quit();
    SDL_Quit();
}

SDL_Texture* creerTextureTexte(const char* texte, SDL_Color couleur, TTF_Font* police) {
    if (!police || !texte || strlen(texte) == 0) {
        return NULL;
    }
    SDL_Surface* surfaceTexte = TTF_RenderUTF8_Blended_Wrapped(police, texte, couleur, LARGEUR_FENETRE * 2);
    if (!surfaceTexte) {
        fprintf(stderr, "TTF_RenderUTF8_Blended_Wrapped: %s for \"%s\"\n", TTF_GetError(), texte);
        return NULL;
    }
    SDL_Texture* textureTexte = SDL_CreateTextureFromSurface(gRendu, surfaceTexte);
    SDL_FreeSurface(surfaceTexte);
    return textureTexte;
}

static void dessinerBouton(const char* texte, SDL_Rect rect, SDL_Color bg, SDL_Color border, SDL_Color txtCol, TTF_Font* police) {
    SDL_SetRenderDrawColor(gRendu, bg.r, bg.g, bg.b, bg.a);
    SDL_RenderFillRect(gRendu, &rect);
    SDL_SetRenderDrawColor(gRendu, border.r, border.g, border.b, border.a);
    SDL_RenderDrawRect(gRendu, &rect);
    SDL_Texture* tex = creerTextureTexte(texte, txtCol, police);
    if (tex) {
        int l, h;
        SDL_QueryTexture(tex, NULL, NULL, &l, &h);
        SDL_Rect rT = {rect.x + (rect.w - l) / 2, rect.y + (rect.h - h) / 2, l, h};
        SDL_RenderCopy(gRendu, tex, NULL, &rT);
        SDL_DestroyTexture(tex);
    }
}

void rendreJeu(const EtatEchiquier* etat, int selectionX, int selectionY, const bool coupsValides[8][8], EtatJeu etatJeuActuel, const char* messageTemporaire, const char* nomBleu, const char* nomRouge) {
    SDL_SetRenderDrawColor(gRendu, COULEUR_FOND_FENETRE_SOMBRE.r, COULEUR_FOND_FENETRE_SOMBRE.g, COULEUR_FOND_FENETRE_SOMBRE.b, COULEUR_FOND_FENETRE_SOMBRE.a);
    SDL_RenderClear(gRendu);

    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            SDL_Rect caseRect = {j * TAILLE_CASE, i * TAILLE_CASE, TAILLE_CASE, TAILLE_CASE};
            SDL_Color couleurCase = (((i + j) % 2) == 0) ? COULEUR_CASE_CLAIRE_SOMBRE : COULEUR_CASE_FONCEE_SOMBRE;
            SDL_SetRenderDrawColor(gRendu, couleurCase.r, couleurCase.g, couleurCase.b, couleurCase.a);
            SDL_RenderFillRect(gRendu, &caseRect);
        }
    }

    if (etat->dernierCoupX1 != -1 && gTextureSurlignageDernierCoup) {
        SDL_Rect r1 = {etat->dernierCoupY1 * TAILLE_CASE, etat->dernierCoupX1 * TAILLE_CASE, TAILLE_CASE, TAILLE_CASE};
        SDL_RenderCopy(gRendu, gTextureSurlignageDernierCoup, NULL, &r1);
        SDL_Rect r2 = {etat->dernierCoupY2 * TAILLE_CASE, etat->dernierCoupX2 * TAILLE_CASE, TAILLE_CASE, TAILLE_CASE};
        SDL_RenderCopy(gRendu, gTextureSurlignageDernierCoup, NULL, &r2);
    }

    if (selectionX != -1 && selectionY != -1 && gTextureSurlignage) {
        SDL_Rect rS = {selectionY * TAILLE_CASE, selectionX * TAILLE_CASE, TAILLE_CASE, TAILLE_CASE};
        SDL_RenderCopy(gRendu, gTextureSurlignage, NULL, &rS);
    }

    if (selectionX != -1 && gTextureCoupValideCercle) {
        int rayonCercle = TAILLE_CASE / 6;
        int diametreCercle = rayonCercle * 2;
        for (int i = 0; i < 8; ++i) {
            for (int j = 0; j < 8; ++j) {
                if (coupsValides[i][j]) {
                    SDL_Rect rC = {j * TAILLE_CASE + (TAILLE_CASE / 2) - rayonCercle, i * TAILLE_CASE + (TAILLE_CASE / 2) - rayonCercle, diametreCercle, diametreCercle};
                    SDL_RenderCopy(gRendu, gTextureCoupValideCercle, NULL, &rC);
                }
            }
        }
    }

    int roiEnEchecX = -1;
    int roiEnEchecY = -1;
    if (estEnEchec(etat, etat->tourDeJeu) && gTextureSurlignageEchec) {
        for (int i = 0; i < 8; ++i) {
            for (int j = 0; j < 8; ++j) {
                if (toupper(etat->echiquier[i][j].symbole) == 'R' && etat->echiquier[i][j].couleur == etat->tourDeJeu) {
                    roiEnEchecX = i;
                    roiEnEchecY = j;
                    goto label_roi_trouve_graphics_jeu;
                }
            }
        }
        label_roi_trouve_graphics_jeu:;
        if (roiEnEchecX != -1) {
            SDL_Rect rE = {roiEnEchecY * TAILLE_CASE, roiEnEchecX * TAILLE_CASE, TAILLE_CASE, TAILLE_CASE};
            SDL_RenderCopy(gRendu, gTextureSurlignageEchec, NULL, &rE);
        }
    }

    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            if (etat->echiquier[i][j].symbole != ' ') {
                int idxC = etat->echiquier[i][j].couleur;
                int idxT = obtenirIndexTexturePiece(etat->echiquier[i][j].symbole);
                if (idxC >= 0 && idxC < 2 && idxT != -1 && gTexturesPieces[idxC][idxT]) {
                    SDL_Rect rD = {j * TAILLE_CASE, i * TAILLE_CASE, TAILLE_CASE, TAILLE_CASE};
                    SDL_RenderCopy(gRendu, gTexturesPieces[idxC][idxT], NULL, &rD);
                }
            }
        }
    }

    SDL_Rect panneauDroit = {LARGEUR_PLATEAU, 0, LARGEUR_PANNEAU_DROIT, HAUTEUR_FENETRE};
    SDL_SetRenderDrawColor(gRendu, 40, 43, 48, 255);
    SDL_RenderFillRect(gRendu, &panneauDroit);

    SDL_Rect btnSauv = {LARGEUR_PLATEAU + 20, HAUTEUR_FENETRE - 70, LARGEUR_PANNEAU_DROIT - 40, 50};
    dessinerBouton("Sauvegarder", btnSauv, COULEUR_ACCENT_BLEU_CLAIR, COULEUR_ACCENT_BLEU_FONCE, COULEUR_TEXTE_CLAIR, gPolice);

    int y_off = 30;
    int l, h;
    SDL_Color cJoueur1Actif = COULEUR_TEXTE_BLANC;
    SDL_Color cInactif = {150, 150, 160, 255};

    const char* nB = (nomBleu && strlen(nomBleu) > 0) ? nomBleu : "Joueur Blanc";
    SDL_Texture* tNB = creerTextureTexte(nB, (etat->tourDeJeu == COULEUR_BLEU) ? cJoueur1Actif : cInactif, gPolice);
    if (tNB) {
        SDL_QueryTexture(tNB, NULL, NULL, &l, &h);
        SDL_Rect rT = {LARGEUR_PLATEAU + (LARGEUR_PANNEAU_DROIT - l) / 2, y_off, l, h};
        SDL_RenderCopy(gRendu, tNB, NULL, &rT);
        SDL_DestroyTexture(tNB);
        y_off += h + 10;
    }

    SDL_Texture* tVS = creerTextureTexte("vs", cInactif, gPolicePetite);
    if (tVS) {
        SDL_QueryTexture(tVS, NULL, NULL, &l, &h);
        SDL_Rect rT = {LARGEUR_PLATEAU + (LARGEUR_PANNEAU_DROIT - l) / 2, y_off, l, h};
        SDL_RenderCopy(gRendu, tVS, NULL, &rT);
        SDL_DestroyTexture(tVS);
        y_off += h + 10;
    }

    const char* nR = (nomRouge && strlen(nomRouge) > 0) ? nomRouge : "Joueur Noir";
    SDL_Texture* tNR = creerTextureTexte(nR, (etat->tourDeJeu == COULEUR_ROUGE) ? cJoueur1Actif : cInactif, gPolice);
    if (tNR) {
        SDL_QueryTexture(tNR, NULL, NULL, &l, &h);
        SDL_Rect rT = {LARGEUR_PLATEAU + (LARGEUR_PANNEAU_DROIT - l) / 2, y_off, l, h};
        SDL_RenderCopy(gRendu, tNR, NULL, &rT);
        SDL_DestroyTexture(tNR);
    }

    if (etatJeuActuel == ETAT_JEU_SAUVEGARDER) {
        rendreMenuSauvegarder();
    } else if (etatJeuActuel == ETAT_JEU_CHOIX_PROMOTION) {
        rendreInterfaceChoixPromotion(selectionX, selectionY, etat->tourDeJeu);
    } else if (etatJeuActuel == ETAT_JEU_MESSAGE_TEMPORAIRE && messageTemporaire && strlen(messageTemporaire) > 0) {
        SDL_Texture* tm = creerTextureTexte(messageTemporaire, COULEUR_TEXTE_CLAIR, gPolicePetite);
        if (tm) {
            SDL_QueryTexture(tm, NULL, NULL, &l, &h);
            SDL_Rect rM = {LARGEUR_PLATEAU + (LARGEUR_PANNEAU_DROIT - l) / 2, HAUTEUR_FENETRE - h - 90, l, h};
            SDL_Rect rF = {rM.x - 10, rM.y - 5, rM.w + 20, rM.h + 10};
            SDL_SetRenderDrawColor(gRendu, 54, 57, 63, 230);
            SDL_SetRenderDrawBlendMode(gRendu, SDL_BLENDMODE_BLEND);
            SDL_RenderFillRect(gRendu, &rF);
            SDL_RenderCopy(gRendu, tm, NULL, &rM);
            SDL_DestroyTexture(tm);
            SDL_SetRenderDrawBlendMode(gRendu, SDL_BLENDMODE_NONE);
        }
    }
}

void rendreInterfaceChoixPromotion(int promX, int promY, int couleurJoueur) {
    SDL_Rect rectsChoix[4];
    SDL_Texture* texturesChoix[4];
    int indicesPieces[] = {obtenirIndexTexturePiece('D'), obtenirIndexTexturePiece('T'), obtenirIndexTexturePiece('F'), obtenirIndexTexturePiece('C')};
    int boiteW = TAILLE_CASE * 2;
    int boiteH = TAILLE_CASE * 2;
    int boiteX = promY * TAILLE_CASE - TAILLE_CASE / 2;
    int boiteY = (couleurJoueur == COULEUR_BLEU) ? promX * TAILLE_CASE : (promX * TAILLE_CASE - TAILLE_CASE);

    if (boiteX < 0) { boiteX = 0; }
    if (boiteX > LARGEUR_PLATEAU - boiteW) { boiteX = LARGEUR_PLATEAU - boiteW; }
    if (boiteY < 0) { boiteY = 0; }
    if (boiteY > HAUTEUR_FENETRE - boiteH) { boiteY = HAUTEUR_FENETRE - boiteH; }

    for (int i = 0; i < 2; ++i) {
        for (int j = 0; j < 2; ++j) {
            int idx = i * 2 + j;
            rectsChoix[idx] = (SDL_Rect){boiteX + j * TAILLE_CASE, boiteY + i * TAILLE_CASE, TAILLE_CASE, TAILLE_CASE};
            texturesChoix[idx] = (couleurJoueur >= 0 && couleurJoueur < 2 && indicesPieces[idx] != -1) ? gTexturesPieces[couleurJoueur][indicesPieces[idx]] : NULL;
        }
    }

    SDL_SetRenderDrawBlendMode(gRendu, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(gRendu, 60, 65, 75, 220);
    for (int i = 0; i < 4; ++i) {
        SDL_RenderFillRect(gRendu, &rectsChoix[i]);
        if (texturesChoix[i]) {
            SDL_RenderCopy(gRendu, texturesChoix[i], NULL, &rectsChoix[i]);
        }
    }
    SDL_SetRenderDrawBlendMode(gRendu, SDL_BLENDMODE_NONE);
}

void rendreMenuPrincipal() {
    SDL_SetRenderDrawColor(gRendu, COULEUR_FOND_FENETRE_SOMBRE.r, COULEUR_FOND_FENETRE_SOMBRE.g, COULEUR_FOND_FENETRE_SOMBRE.b, COULEUR_FOND_FENETRE_SOMBRE.a);
    SDL_RenderClear(gRendu);

    SDL_Texture* texTitre = creerTextureTexte("Jeu d'Échecs", COULEUR_TEXTE_CLAIR, gPoliceGrande);
    int lTitre = 0, hTitre = 0;
    if (texTitre) {
        SDL_QueryTexture(texTitre, NULL, NULL, &lTitre, &hTitre);
        SDL_Rect rT = {(LARGEUR_FENETRE - lTitre) / 2, HAUTEUR_FENETRE / 7, lTitre, hTitre};
        SDL_RenderCopy(gRendu, texTitre, NULL, &rT);
        SDL_DestroyTexture(texTitre);
    }

    int nbBtn = 5;
    int hBtn = HAUTEUR_FENETRE / 14.5; if(hBtn < 40) hBtn = 40; if(hBtn > 60) hBtn = 60;
    int espace = HAUTEUR_FENETRE / 44.0; if(espace < 12) espace = 12; if(espace > 22) espace = 22;
    int lBtn = LARGEUR_FENETRE / 2.2;
    if (lBtn < 280) lBtn = 280;

    int xBtn = (LARGEUR_FENETRE - lBtn) / 2;
    int yDebut = HAUTEUR_FENETRE / 7 + hTitre + HAUTEUR_FENETRE / 13.3;

    SDL_Rect btns[] = {
        {xBtn, yDebut, lBtn, hBtn},
        {xBtn, yDebut + 1 * (hBtn + espace), lBtn, hBtn},
        {xBtn, yDebut + 2 * (hBtn + espace), lBtn, hBtn},
        {xBtn, yDebut + 3 * (hBtn + espace), lBtn, hBtn},
        {xBtn, yDebut + 4 * (hBtn + espace), lBtn, hBtn}
    };
    const char* txts[] = {"Joueur vs Joueur", "Joueur vs IA", "Charger / Gérer", "Règles du Jeu", "Quitter"};

    for (int i = 0; i < nbBtn; ++i) {
        if (i == nbBtn - 1) {
            dessinerBouton(txts[i], btns[i], COULEUR_ACCENT_ROUGE, COULEUR_ACCENT_ROUGE_FONCE, COULEUR_TEXTE_CLAIR, gPolice);
        } else {
            dessinerBouton(txts[i], btns[i], COULEUR_ELEMENT_FOND_SOMBRE, COULEUR_ELEMENT_CONTOUR_SOMBRE, COULEUR_TEXTE_CLAIR, gPolice);
        }
    }
}

void rendreMenuCharger(bool slots_existants[NB_EMPLACEMENTS_SAUVEGARDE], char noms_sauvegardes[NB_EMPLACEMENTS_SAUVEGARDE][MAX_NOM_SAUVEGARDE]) {
    SDL_SetRenderDrawColor(gRendu, COULEUR_FOND_FENETRE_SOMBRE.r, COULEUR_FOND_FENETRE_SOMBRE.g, COULEUR_FOND_FENETRE_SOMBRE.b, COULEUR_FOND_FENETRE_SOMBRE.a);
    SDL_RenderClear(gRendu);
    SDL_Texture* texTitre = creerTextureTexte("Charger une Partie", COULEUR_TEXTE_CLAIR, gPoliceGrande);
    int lT = 0, hT = 0;
    if (texTitre) {
        SDL_QueryTexture(texTitre, NULL, NULL, &lT, &hT);
        SDL_Rect rT = {(LARGEUR_FENETRE - lT) / 2, HAUTEUR_FENETRE / 8, lT, hT};
        SDL_RenderCopy(gRendu, texTitre, NULL, &rT);
        SDL_DestroyTexture(texTitre);
    }
    int lBtn = LARGEUR_FENETRE / 1.8;
    if (lBtn < 350) lBtn = 350;

    int hBtn = HAUTEUR_FENETRE / 16.0; if(hBtn < 40) hBtn = 40; if(hBtn > 55) hBtn = 55;
    int espace = HAUTEUR_FENETRE / 53.0; if(espace < 10) espace = 10; if(espace > 18) espace = 18;
    int yDebut = HAUTEUR_FENETRE / 8 + hT + HAUTEUR_FENETRE / 16.0;

    SDL_Color cTVide = {140, 142, 145, 255}, cBVideBg = {40, 43, 47, 255}, cBVideBo = {48, 51, 56, 255};

    for (int i = 0; i < NB_EMPLACEMENTS_SAUVEGARDE; ++i) {
        SDL_Rect btnS = {(LARGEUR_FENETRE - lBtn) / 2, yDebut + i * (hBtn + espace), lBtn, hBtn};
        bool ex = slots_existants[i];
        char txtS[MAX_NOM_SAUVEGARDE + 20];
        snprintf(txtS, sizeof(txtS), "Emplacement %d: %s", i + 1, ex ? noms_sauvegardes[i] : "(Vide)");
        dessinerBouton(txtS, btnS, ex ? COULEUR_ELEMENT_FOND_SOMBRE : cBVideBg, ex ? COULEUR_ELEMENT_CONTOUR_SOMBRE : cBVideBo, ex ? COULEUR_TEXTE_CLAIR : cTVide, gPolicePetite);
    }
    SDL_Rect btnR = {(LARGEUR_FENETRE - lBtn) / 2, yDebut + NB_EMPLACEMENTS_SAUVEGARDE * (hBtn + espace) + espace, lBtn, hBtn};
    dessinerBouton("Retour au Menu", btnR, COULEUR_ELEMENT_FOND_SOMBRE, COULEUR_ELEMENT_CONTOUR_SOMBRE, COULEUR_TEXTE_CLAIR, gPolice);
}

void rendreMenuOptionsCharger(int slotSelectionne, const char* nomSauvegarde) {
    SDL_Rect fondOpt = {LARGEUR_FENETRE / 4, HAUTEUR_FENETRE / 4, LARGEUR_FENETRE / 2, HAUTEUR_FENETRE / 1.8};
    if (fondOpt.w < 380) fondOpt.w = 380;
    if (fondOpt.x + fondOpt.w > LARGEUR_FENETRE - 20) fondOpt.x = (LARGEUR_FENETRE - fondOpt.w) / 2;
    if (fondOpt.h < 340) fondOpt.h = 340;
    if (fondOpt.y + fondOpt.h > HAUTEUR_FENETRE - 20) fondOpt.y = (HAUTEUR_FENETRE - fondOpt.h) / 2;

    SDL_SetRenderDrawBlendMode(gRendu, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(gRendu, 30, 33, 36, 245);
    SDL_RenderFillRect(gRendu, &fondOpt);
    SDL_SetRenderDrawColor(gRendu, 70, 73, 78, 255);
    SDL_RenderDrawRect(gRendu, &fondOpt);
    SDL_SetRenderDrawBlendMode(gRendu, SDL_BLENDMODE_NONE);

    char titre[MAX_NOM_SAUVEGARDE + 30];
    snprintf(titre, sizeof(titre), "Slot %d: %s", slotSelectionne, nomSauvegarde);
    SDL_Texture* texT = creerTextureTexte(titre, COULEUR_TEXTE_CLAIR, gPolice);
    int lT = 0, hT = 0, yOff = fondOpt.y + fondOpt.h * 0.08;
    if (texT) {
        SDL_QueryTexture(texT, NULL, NULL, &lT, &hT);
        SDL_Rect rT = {fondOpt.x + (fondOpt.w - lT) / 2, yOff, lT, hT};
        SDL_RenderCopy(gRendu, texT, NULL, &rT);
        SDL_DestroyTexture(texT);
        yOff += hT + fondOpt.h * 0.1;
    }

    const char* opts[] = {"Charger", "Renommer", "Supprimer", "Annuler"};
    int nbOpt = 4;
    int hBtn = fondOpt.h * 0.13; if(hBtn < 40) hBtn=40; if(hBtn > 55) hBtn=55;
    int espace = fondOpt.h * 0.04; if(espace < 10) espace=10; if(espace > 18) espace = 18;
    int lBtn = fondOpt.w * 0.8;
    if (lBtn < 220) lBtn = 220;


    for (int i = 0; i < nbOpt; ++i) {
        SDL_Rect btn = {fondOpt.x + (fondOpt.w - lBtn) / 2, yOff + i * (hBtn + espace), lBtn, hBtn};
        if (i == 0) {
            dessinerBouton(opts[i], btn, COULEUR_ACCENT_BLEU_CLAIR, COULEUR_ACCENT_BLEU_FONCE, COULEUR_TEXTE_CLAIR, gPolice);
        } else if (i == 1) {
            dessinerBouton(opts[i], btn, COULEUR_ELEMENT_FOND_SOMBRE, COULEUR_ELEMENT_CONTOUR_SOMBRE, COULEUR_TEXTE_CLAIR, gPolice);
        } else if (i == 2) {
            dessinerBouton(opts[i], btn, COULEUR_ACCENT_ROUGE, COULEUR_ACCENT_ROUGE_FONCE, COULEUR_TEXTE_CLAIR, gPolice);
        } else {
            dessinerBouton(opts[i], btn, COULEUR_ELEMENT_FOND_SOMBRE, COULEUR_ELEMENT_CONTOUR_SOMBRE, COULEUR_TEXTE_GRIS, gPolice);
        }
    }
}

void rendreMenuSauvegarder() {
    SDL_Rect rFond = {LARGEUR_PLATEAU + 10, 20, LARGEUR_PANNEAU_DROIT - 20, HAUTEUR_FENETRE - 40 - 70 - 20};
    SDL_SetRenderDrawColor(gRendu, 35, 38, 42, 255);
    SDL_RenderFillRect(gRendu, &rFond);
    SDL_SetRenderDrawColor(gRendu, 50, 53, 58, 255);
    SDL_RenderDrawRect(gRendu, &rFond);

    SDL_Texture* texT = creerTextureTexte("Sauvegarder Partie", COULEUR_TEXTE_CLAIR, gPolicePetite);
    int lT = 0, hT = 0, yOff = rFond.y + 15;
    if (texT) {
        SDL_QueryTexture(texT, NULL, NULL, &lT, &hT);
        SDL_Rect rT = {rFond.x + (rFond.w - lT) / 2, yOff, lT, hT};
        SDL_RenderCopy(gRendu, texT, NULL, &rT);
        SDL_DestroyTexture(texT);
        yOff += hT + 15;
    }

    int lBtn = rFond.w - 30, hBtn = 38, espace = 8;
    if (hBtn * (NB_EMPLACEMENTS_SAUVEGARDE + 1) + espace * NB_EMPLACEMENTS_SAUVEGARDE > rFond.h - (yOff - rFond.y) - 10) {
        hBtn = (rFond.h - (yOff - rFond.y) - 10 - espace * NB_EMPLACEMENTS_SAUVEGARDE) / (NB_EMPLACEMENTS_SAUVEGARDE + 1);
        if (hBtn < 25) hBtn = 25;
    }
    SDL_Color cABg = {60, 63, 68, 255}, cATx = {180, 182, 185, 255};

    for (int i = 0; i < NB_EMPLACEMENTS_SAUVEGARDE; ++i) {
        SDL_Rect btnS = {rFond.x + (rFond.w - lBtn) / 2, yOff + i * (hBtn + espace), lBtn, hBtn};
        char txtS[MAX_NOM_SAUVEGARDE + 20], nomA[MAX_NOM_SAUVEGARDE] = "(Vide)";
        obtenirNomSauvegarde(i + 1, nomA, sizeof(nomA));
        snprintf(txtS, sizeof(txtS), "%d: %s", i + 1, nomA);
        dessinerBouton(txtS, btnS, COULEUR_ELEMENT_FOND_SOMBRE, COULEUR_ELEMENT_CONTOUR_SOMBRE, COULEUR_TEXTE_CLAIR, gPolicePetite);
    }
    SDL_Rect btnA = {rFond.x + (rFond.w - lBtn) / 2, yOff + NB_EMPLACEMENTS_SAUVEGARDE * (hBtn + espace), lBtn, hBtn};
    dessinerBouton("Annuler", btnA, cABg, cABg, cATx, gPolicePetite);
}

void rendreSaisieTexte(const char* instruction, const char* buffer, const char* titrePopup) {
    SDL_Rect fondSaisie = {LARGEUR_FENETRE / 4, HAUTEUR_FENETRE / 3, LARGEUR_FENETRE / 2, HAUTEUR_FENETRE / 3.0};
    if (fondSaisie.w < 320) fondSaisie.w = 320;
    if (fondSaisie.x + fondSaisie.w > LARGEUR_FENETRE - 20) fondSaisie.x = (LARGEUR_FENETRE - fondSaisie.w) / 2;
    if (fondSaisie.h < 220) fondSaisie.h = 220;
    if (fondSaisie.y + fondSaisie.h > HAUTEUR_FENETRE - 20) fondSaisie.y = (HAUTEUR_FENETRE - fondSaisie.h) / 2;

    SDL_SetRenderDrawBlendMode(gRendu, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(gRendu, 40, 43, 48, 245);
    SDL_RenderFillRect(gRendu, &fondSaisie);
    SDL_SetRenderDrawColor(gRendu, 70, 73, 78, 255);
    SDL_RenderDrawRect(gRendu, &fondSaisie);
    SDL_SetRenderDrawBlendMode(gRendu, SDL_BLENDMODE_NONE);

    int yOff = fondSaisie.y + fondSaisie.h * 0.1;
    SDL_Texture* texPT = creerTextureTexte(titrePopup, COULEUR_TEXTE_CLAIR, gPolice);
    if (texPT) {
        int l, h;
        SDL_QueryTexture(texPT, NULL, NULL, &l, &h);
        SDL_Rect rT = {fondSaisie.x + (fondSaisie.w - l) / 2, yOff, l, h};
        SDL_RenderCopy(gRendu, texPT, NULL, &rT);
        SDL_DestroyTexture(texPT);
        yOff += h + fondSaisie.h * 0.08;
    }

    SDL_Texture* texInst = creerTextureTexte(instruction, COULEUR_TEXTE_GRIS, gPolicePetite);
    if (texInst) {
        int l, h;
        SDL_QueryTexture(texInst, NULL, NULL, &l, &h);
        SDL_Rect rI = {fondSaisie.x + (fondSaisie.w - l) / 2, yOff, l, h};
        SDL_RenderCopy(gRendu, texInst, NULL, &rI);
        SDL_DestroyTexture(texInst);
        yOff += h + fondSaisie.h * 0.06;
    }

    SDL_Rect rC = {fondSaisie.x + fondSaisie.w * 0.1, yOff, fondSaisie.w * 0.8, fondSaisie.h * 0.2};
    SDL_SetRenderDrawColor(gRendu, 30, 33, 36, 255);
    SDL_RenderFillRect(gRendu, &rC);
    SDL_SetRenderDrawColor(gRendu, 80, 83, 88, 255);
    SDL_RenderDrawRect(gRendu, &rC);

    if (strlen(buffer) > 0) {
        SDL_Texture* texBuf = creerTextureTexte(buffer, COULEUR_TEXTE_CLAIR, gPolice);
        if (texBuf) {
            int l, h;
            SDL_QueryTexture(texBuf, NULL, NULL, &l, &h);
            SDL_Rect rB = {rC.x + 10, rC.y + (rC.h - h) / 2, l, h};
            SDL_Rect clipR = rC;
            clipR.x += 5; clipR.w -= 10;
            SDL_RenderSetClipRect(gRendu, &clipR);
            SDL_RenderCopy(gRendu, texBuf, NULL, &rB);
            SDL_RenderSetClipRect(gRendu, NULL);
            SDL_DestroyTexture(texBuf);
        }
    }
    yOff += rC.h + fondSaisie.h * 0.06;
    SDL_Texture* texInfo = creerTextureTexte("Entrée pour valider, Échap pour annuler", COULEUR_TEXTE_GRIS, gPolicePetite);
    if (texInfo) {
        int l, h;
        SDL_QueryTexture(texInfo, NULL, NULL, &l, &h);
        SDL_Rect rI = {fondSaisie.x + (fondSaisie.w - l) / 2, yOff, l, h};
        SDL_RenderCopy(gRendu, texInfo, NULL, &rI);
        SDL_DestroyTexture(texInfo);
    }
}

void calculerHauteurRegles() {
    gHauteurTotaleRegles = 0;
    if (gPolicePetite != NULL && gPolice != NULL && gPoliceGrande != NULL) {
        TTF_SizeText(gPoliceGrande, lignesRegles[0], NULL, &gHauteurLigneRegles);
        gHauteurTotaleRegles = gHauteurLigneRegles + 15 * HAUTEUR_FENETRE / 800;
        int hPetite = TTF_FontHeight(gPolicePetite) + 4 * HAUTEUR_FENETRE / 800;
        int hNormale = TTF_FontHeight(gPolice) + 4 * HAUTEUR_FENETRE / 800;

        for (int i = 1; i < gNbLignesRegles; ++i) {
            if (strlen(lignesRegles[i]) > 0) {
                if (i >= gNbLignesRegles - 6 && i <= gNbLignesRegles - 3) {
                    gHauteurTotaleRegles += hNormale;
                } else {
                    gHauteurTotaleRegles += hPetite;
                }
            } else {
                gHauteurTotaleRegles += hPetite / 2;
            }
        }
        gHauteurTotaleRegles += 50 * HAUTEUR_FENETRE / 800;
    }
}

void rendreRegles() {
    SDL_SetRenderDrawColor(gRendu, COULEUR_FOND_FENETRE_SOMBRE.r, COULEUR_FOND_FENETRE_SOMBRE.g, COULEUR_FOND_FENETRE_SOMBRE.b, COULEUR_FOND_FENETRE_SOMBRE.a);
    SDL_RenderClear(gRendu);
    int yPos = 50 * HAUTEUR_FENETRE / 800 - gScrollOffsetY;
    int mHaut = 30 * HAUTEUR_FENETRE / 800;
    int mBas = HAUTEUR_FENETRE - 40 * HAUTEUR_FENETRE / 800;
    calculerHauteurRegles();

    for (int i = 0; i < gNbLignesRegles; ++i) {
        TTF_Font* police = (i == 0) ? gPoliceGrande : ((i >= gNbLignesRegles - 6 && i <= gNbLignesRegles - 3) ? gPolice : gPolicePetite);
        int hLigneCourante = TTF_FontHeight(police) + 4 * HAUTEUR_FENETRE / 800;
        if (i == 0) {
            hLigneCourante = TTF_FontHeight(gPoliceGrande) + 6 * HAUTEUR_FENETRE / 800;
        }
        if (strlen(lignesRegles[i]) == 0) {
            hLigneCourante = (TTF_FontHeight(gPolicePetite) + 4 * HAUTEUR_FENETRE / 800) / 2;
        }

        if (yPos + hLigneCourante > mHaut && yPos < mBas) {
            SDL_Color couleur = COULEUR_TEXTE_GRIS;
            if (i >= gNbLignesRegles - 6 && i <= gNbLignesRegles - 3) {
                couleur = COULEUR_ACCENT_BLEU_CLAIR;
            } else if (i == gNbLignesRegles - 1) {
                couleur = (SDL_Color){120, 120, 130, 255};
            } else if (i == 0) {
                couleur = COULEUR_TEXTE_CLAIR;
            }

            if (strlen(lignesRegles[i]) > 0 && police) {
                SDL_Texture* texL = creerTextureTexte(lignesRegles[i], couleur, police);
                if (texL) {
                    int l, h_tex;
                    SDL_QueryTexture(texL, NULL, NULL, &l, &h_tex);
                    SDL_Rect rD = {(LARGEUR_FENETRE - l) / 2, yPos, l, h_tex};
                    if (rD.x < 50 * HAUTEUR_FENETRE / 800) rD.x = 50 * HAUTEUR_FENETRE / 800;
                    if (rD.x + l > LARGEUR_FENETRE - 50 * HAUTEUR_FENETRE / 800) rD.w = (LARGEUR_FENETRE - 50 * HAUTEUR_FENETRE / 800) - rD.x;

                    if (rD.y < mBas && rD.y + h_tex > mHaut) {
                        SDL_RenderCopy(gRendu, texL, NULL, &rD);
                    }
                    SDL_DestroyTexture(texL);
                }
            }
        }
        yPos += hLigneCourante + ((i == 0) ? (15 * HAUTEUR_FENETRE / 800) : 0);
        if (yPos >= HAUTEUR_FENETRE - 40 * HAUTEUR_FENETRE / 800 && i > 0) {
            break;
        }
    }

    SDL_Rect rIS = {0, HAUTEUR_FENETRE - 30 * HAUTEUR_FENETRE / 800, LARGEUR_FENETRE, 30 * HAUTEUR_FENETRE / 800};
    SDL_Color fondInfoScroll = {COULEUR_FOND_FENETRE_SOMBRE.r - 5 > 0 ? COULEUR_FOND_FENETRE_SOMBRE.r - 5 : 0,
                                COULEUR_FOND_FENETRE_SOMBRE.g - 5 > 0 ? COULEUR_FOND_FENETRE_SOMBRE.g - 5 : 0,
                                COULEUR_FOND_FENETRE_SOMBRE.b - 5 > 0 ? COULEUR_FOND_FENETRE_SOMBRE.b - 5 : 0, 255};
    SDL_SetRenderDrawColor(gRendu, fondInfoScroll.r, fondInfoScroll.g, fondInfoScroll.b, fondInfoScroll.a);
    SDL_RenderFillRect(gRendu, &rIS);
    SDL_Texture* texSI = creerTextureTexte("Molette/Flèches pour naviguer, Échap/Clic pour quitter", COULEUR_TEXTE_GRIS, gPolicePetite);
    if (texSI) {
        int l, h;
        SDL_QueryTexture(texSI, NULL, NULL, &l, &h);
        SDL_Rect rS = {(LARGEUR_FENETRE - l) / 2, HAUTEUR_FENETRE - h - 5 * HAUTEUR_FENETRE / 800, l, h};
        SDL_RenderCopy(gRendu, texSI, NULL, &rS);
        SDL_DestroyTexture(texSI);
    }
}