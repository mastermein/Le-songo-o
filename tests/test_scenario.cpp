// Scenario ecrit d'avance : 10 coups, rejoues et verifies. Sans fenetre ni son.
// Puis deux copies de la logique, nourries des memes coups, doivent finir dans le meme etat.
#include "../regles/partie.h"
#include "verif.h"

using namespace songo;

static const int COUPS[10] = {4, 11, 2, 10, 4, 12, 5, 9, 1, 9};

// Etat attendu apres les 2 premiers coups : calcule a la main
//   coup 4  (joueur 0) : 5 graines -> trous 5,6,7,8,9
//   coup 11 (joueur 1) : 5 graines -> trous 12,13,0,1,2
static const int APRES_DEUX[14] = {6, 6, 6, 5, 0, 6, 6, 6, 6, 6, 5, 0, 6, 6};

// Etat attendu apres les 10 coups : "photo de reference" prise a la premiere execution,
// recoupee avec un second calcul independant (non-regression : si les regles changent,
// ce test echoue et oblige a verifier que le changement est voulu).
static const int APRES_DIX[14] = {10, 0, 1, 8, 2, 1, 9, 9, 9, 0, 1, 3, 2, 10};

static bool PlateauEgal(const Partie& p, const int attendu[14]) {
    for (int i = 0; i < NB_TROUS; i++) {
        if (p.plateau.graines[i] != attendu[i]) return false;
    }
    return true;
}

static void Rejouer(Partie& p) {
    p.Initialiser(0);
    for (int i = 0; i < 10; i++) p.Jouer(COUPS[i]);
}

int main() {
    Ecrire("[scenario de dix etapes]\n");
    Partie p; p.Initialiser(0);
    bool toutLegal = true, toursAlternes = true, rienDePerdu = true;

    for (int i = 0; i < 10; i++) {
        int joueurAvant = p.joueurCourant;
        if (p.VerifierCoup(COUPS[i]) != CodeCoup::Ok) toutLegal = false;
        p.Jouer(COUPS[i]);
        if (p.joueurCourant == joueurAvant) toursAlternes = false;
        if (p.plateau.Total() + p.reserve[0] + p.reserve[1] != 70) rienDePerdu = false;
        if (i == 1) Verifier(PlateauEgal(p, APRES_DEUX), "apres 2 coups : plateau attendu (calcule a la main)");
    }
    Verifier(toutLegal, "les 10 coups sont tous legaux");
    Verifier(toursAlternes, "les joueurs jouent a tour de role");
    Verifier(rienDePerdu, "a chaque etape : plateau + reserves = 70 graines");
    Verifier(PlateauEgal(p, APRES_DIX), "apres 10 coups : plateau attendu");
    Verifier(p.reserve[0] == 3 && p.reserve[1] == 2, "apres 10 coups : reserves 3 et 2");
    Verifier(p.nombreCoups == 10 && p.joueurCourant == 0, "10 coups joues, au joueur 0 de jouer");
    Verifier(p.etat == Etat::EnCours, "la partie est encore en cours");

    Ecrire("[deux copies de la logique]\n");
    Partie copieA, copieB;
    Rejouer(copieA);
    Rejouer(copieB);
    Verifier(copieA.Identique(copieB), "deux copies, memes coups, meme etat final");
    Verifier(copieA.Identique(p), "rejouer la partie donne exactement le meme resultat");

    return Bilan();
}
