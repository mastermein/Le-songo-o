#include "plateau.h"

namespace songo {

void Plateau::Initialiser() {
    for (int i = 0; i < NB_TROUS; i++) graines[i] = GRAINES_DEPART;
}

int Plateau::Total() const {
    int somme = 0;
    for (int i = 0; i < NB_TROUS; i++) somme += graines[i];
    return somme;
}

int Plateau::TotalCamp(int joueur) const {
    int somme = 0;
    int debut = joueur * TROUS_PAR_JOUEUR;
    for (int i = debut; i < debut + TROUS_PAR_JOUEUR; i++) somme += graines[i];
    return somme;
}

}  // namespace songo
