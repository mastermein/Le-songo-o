#include "partie.h"

namespace songo {

void Partie::Initialiser(int premierJoueur) {
    plateau.Initialiser();
    reserve[0] = 0;
    reserve[1] = 0;
    joueurCourant = (premierJoueur == 1) ? 1 : 0;
    nombreCoups = 0;
    etat = Etat::EnCours;
    journal.Vider();
}

CodeCoup Partie::VerifierCoup(int trou) const {
    if (etat != Etat::EnCours) return CodeCoup::PartieFinie;
    if (trou < 0 || trou >= NB_TROUS) return CodeCoup::TrouInvalide;
    if (Proprietaire(trou) != joueurCourant) return CodeCoup::PasSonTrou;
    if (plateau.graines[trou] == 0) return CodeCoup::TrouVide;
    return CodeCoup::Ok;
}

CodeCoup Partie::Jouer(int trou) {
    CodeCoup code = VerifierCoup(trou);
    if (code != CodeCoup::Ok) return code;

    journal.Vider();
    int joueur = joueurCourant;
    int arrivee = Semer(plateau, trou, joueur, journal);
    reserve[joueur] += Capturer(plateau, arrivee, joueur, journal);
    nombreCoups++;
    joueurCourant = 1 - joueur;
    MettreAJourEtat();
    return CodeCoup::Ok;
}

void Partie::MettreAJourEtat() {
    if (reserve[0] > SEUIL_VICTOIRE) {
        etat = Etat::VictoireJoueur0;
    } else if (reserve[1] > SEUIL_VICTOIRE) {
        etat = Etat::VictoireJoueur1;
    } else if (plateau.TotalCamp(joueurCourant) == 0 || nombreCoups >= COUPS_MAX) {
        // Fin : chacun ajoute les graines de son camp a sa reserve.
        int t0 = TotalJoueur(0);
        int t1 = TotalJoueur(1);
        if (t0 > t1)      etat = Etat::VictoireJoueur0;
        else if (t1 > t0) etat = Etat::VictoireJoueur1;
        else              etat = Etat::Egalite;
    }
    if (etat == Etat::VictoireJoueur0)      journal.Ajouter(Evenement::Fin(0));
    else if (etat == Etat::VictoireJoueur1) journal.Ajouter(Evenement::Fin(1));
    else if (etat == Etat::Egalite)         journal.Ajouter(Evenement::Fin(-1));
}

bool Partie::Identique(const Partie& autre) const {
    for (int i = 0; i < NB_TROUS; i++) {
        if (plateau.graines[i] != autre.plateau.graines[i]) return false;
    }
    return reserve[0] == autre.reserve[0] && reserve[1] == autre.reserve[1]
        && joueurCourant == autre.joueurCourant
        && nombreCoups == autre.nombreCoups
        && etat == autre.etat;
}

}  // namespace songo
