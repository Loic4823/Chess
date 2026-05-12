#include "save_load.h"
#include "constants.h"
#include "types.h"

#include <stdio.h>
#include <string.h>
#include <errno.h>

bool sauvegarderPartie(int slot, const EtatEchiquier* etat, const char* nomSauvegarde, int gameMode) {
    if (slot < 1 || slot > NB_EMPLACEMENTS_SAUVEGARDE) {
        fprintf(stderr, "Numéro d'emplacement de sauvegarde invalide : %d\n", slot);
        return false;
    }
    char nomFichier[256];
    snprintf(nomFichier, sizeof(nomFichier), CHEMIN_SAUVEGARDE_FORMAT, slot);

    SauvegardePartie sauvegarde;
    sauvegarde.magic = MAGIC_NUMBER;
    strncpy(sauvegarde.nomSauvegarde, nomSauvegarde, MAX_NOM_SAUVEGARDE - 1);
    sauvegarde.nomSauvegarde[MAX_NOM_SAUVEGARDE - 1] = '\0';
    sauvegarde.gameMode = gameMode;
    memcpy(&sauvegarde.etat, etat, sizeof(EtatEchiquier));

    FILE* f = fopen(nomFichier, "wb");
    if (f == NULL) {
        perror("Erreur lors de l'ouverture du fichier de sauvegarde en écriture");
        return false;
    }

    size_t ecrit = fwrite(&sauvegarde, sizeof(SauvegardePartie), 1, f);
    fclose(f);

    if (ecrit != 1) {
        fprintf(stderr, "Erreur lors de l'écriture dans le fichier de sauvegarde %s\n", nomFichier);
        return false;
    }
    return true;
}

bool chargerPartie(int slot, SauvegardePartie* sauvegarde) {
     if (slot < 1 || slot > NB_EMPLACEMENTS_SAUVEGARDE) {
         fprintf(stderr, "Numéro d'emplacement de chargement invalide : %d\n", slot);
         return false;
     }
    char nomFichier[256];
    snprintf(nomFichier, sizeof(nomFichier), CHEMIN_SAUVEGARDE_FORMAT, slot);

    FILE* f = fopen(nomFichier, "rb");
    if (f == NULL) {
        return false;
    }

    size_t lu = fread(sauvegarde, sizeof(SauvegardePartie), 1, f);
    fclose(f);

    if (lu != 1 || sauvegarde->magic != MAGIC_NUMBER) {
        fprintf(stderr, "Erreur lors de la lecture ou validation du fichier de sauvegarde %s\n", nomFichier);
        return false;
    }
    return true;
}

bool obtenirNomSauvegarde(int slot, char* nomBuffer, size_t bufferSize) {
    if (slot < 1 || slot > NB_EMPLACEMENTS_SAUVEGARDE || !nomBuffer || bufferSize == 0) {
        return false;
    }
    char nomFichier[256];
    snprintf(nomFichier, sizeof(nomFichier), CHEMIN_SAUVEGARDE_FORMAT, slot);

    FILE* f = fopen(nomFichier, "rb");
    if (f == NULL) {
        strncpy(nomBuffer, "(Vide)", bufferSize -1);
        nomBuffer[bufferSize - 1] = '\0';
        return false;
    }

    SauvegardePartie tempSauvegarde;
    size_t lu = fread(&tempSauvegarde, sizeof(SauvegardePartie), 1, f);
    fclose(f);

    if (lu != 1 || tempSauvegarde.magic != MAGIC_NUMBER) {
         strncpy(nomBuffer, "(Invalide)", bufferSize -1);
         nomBuffer[bufferSize - 1] = '\0';
        return false;
    }

    strncpy(nomBuffer, tempSauvegarde.nomSauvegarde, bufferSize - 1);
    nomBuffer[bufferSize - 1] = '\0';
    return true;
}

bool supprimerSauvegarde(int slot) {
    if (slot < 1 || slot > NB_EMPLACEMENTS_SAUVEGARDE) {
        return false;
    }
    char nomFichier[256];
    snprintf(nomFichier, sizeof(nomFichier), CHEMIN_SAUVEGARDE_FORMAT, slot);

    if (remove(nomFichier) == 0) {
        return true;
    } else {
        fprintf(stderr,"Erreur lors de la suppression de %s: %s\n", nomFichier, strerror(errno));
        return false;
    }
}

bool renommerSauvegarde(int slot, const char* nouveauNom) {
    if (slot < 1 || slot > NB_EMPLACEMENTS_SAUVEGARDE || !nouveauNom) {
        return false;
    }

    SauvegardePartie sauvegarde;
    if (!chargerPartie(slot, &sauvegarde)) {
        fprintf(stderr, "Impossible de charger la sauvegarde %d pour la renommer.\n", slot);
        return false;
    }

    strncpy(sauvegarde.nomSauvegarde, nouveauNom, MAX_NOM_SAUVEGARDE - 1);
    sauvegarde.nomSauvegarde[MAX_NOM_SAUVEGARDE - 1] = '\0';

    if (sauvegarderPartie(slot, &sauvegarde.etat, sauvegarde.nomSauvegarde, sauvegarde.gameMode)) {
        return true;
    } else {
        fprintf(stderr, "Erreur lors de la sauvegarde de la sauvegarde renommée %d.\n", slot);
        return false;
    }
}