#ifndef INPUT_H
#define INPUT_H

#include <stdbool.h>
#include <SDL2/SDL_events.h>
#include "types.h"

void calculerCoupsValides(const EtatEchiquier* etat, int selX, int selY, bool coupsValides[8][8]);
char gererClicPromotion(const SDL_Event* e, int promX, int promY, int couleurJoueur);
bool gererSaisieTexteSDL(SDL_Event* e, char* buffer, int bufferSize, bool* saisieTerminee);

#endif