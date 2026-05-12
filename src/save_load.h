#ifndef SAVE_LOAD_H
#define SAVE_LOAD_H

#include "types.h"
#include <stdbool.h>
#include <stddef.h>

bool sauvegarderPartie(int slot, const EtatEchiquier* etat, const char* nomSauvegarde, int gameMode);
bool chargerPartie(int slot, SauvegardePartie* sauvegarde);
bool obtenirNomSauvegarde(int slot, char* nomBuffer, size_t bufferSize);
bool supprimerSauvegarde(int slot);
bool renommerSauvegarde(int slot, const char* nouveauNom);

#endif