#include "coup.h"

namespace songo {

int Semer(Plateau& plateau, int trou, int joueur, JournalEvenements& journal) {
    int reste = plateau.graines[trou];
    plateau.graines[trou] = 0;
    int courant = trou;
    while (reste > 0) {
        courant = TrouSuivant(courant);
        if (courant == trou) continue;   // grand semis : on saute le trou de depart
        plateau.graines[courant] += 1;
        journal.Ajouter(Evenement::Semis(joueur, courant));
        reste--;
    }
    return courant;
}

int Capturer(Plateau& plateau, int trouArrivee, int joueur, JournalEvenements& journal) {
    int total = 0;
    int courant = trouArrivee;
    // On ne capture que chez l'adversaire ; on s'arrete des qu'un trou ne convient pas.
    while (Proprietaire(courant) != joueur) {
        int n = plateau.graines[courant];
        if (n < PRISE_MIN || n > PRISE_MAX) break;
        plateau.graines[courant] = 0;
        total += n;
        journal.Ajouter(Evenement::Prise(joueur, courant, n));
        courant = TrouPrecedent(courant);
    }
    return total;
}

}  // namespace songo
