#pragma once
// Partie : le plateau, les reserves, a qui le tour, et la fin de partie.
// Aucune partie du jeu ne tire au hasard ici : le premier joueur est donne
// par l'appelant. Avec les memes coups, on rejoue donc la meme partie a l'identique.
#include "plateau.h"
#include "coup.h"
#include "evenement.h"

namespace songo {

constexpr int SEUIL_VICTOIRE = 35;  // plus de 35 graines en reserve = victoire immediate
constexpr int COUPS_MAX = 200;      // garde-fou : au-dela, la partie s'arrete

enum class Etat { EnCours, VictoireJoueur0, VictoireJoueur1, Egalite };

enum class CodeCoup { Ok, PartieFinie, TrouInvalide, PasSonTrou, TrouVide };

struct Partie {
    Plateau plateau;
    int reserve[2];          // graines capturees par chaque joueur
    int joueurCourant;       // 0 ou 1
    int nombreCoups;
    Etat etat;
    JournalEvenements journal;   // evenements du dernier coup joue

    void Initialiser(int premierJoueur);
    CodeCoup VerifierCoup(int trou) const;
    CodeCoup Jouer(int trou);    // ne change rien si le coup est refuse
    void MettreAJourEtat();

    bool Terminee() const { return etat != Etat::EnCours; }
    int TotalJoueur(int joueur) const { return reserve[joueur] + plateau.TotalCamp(joueur); }
    bool Identique(const Partie& autre) const;  // meme etat (le journal est ignore)
};

}  // namespace songo
