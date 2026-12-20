// Tests de la logique sur beaucoup de parties entieres. Sans fenetre ni son.
//  - 1000 parties jouees jusqu'au bout par des coups pseudo-aleatoires (toujours les memes) :
//    a chaque coup, aucune graine ne se perd ni n'apparait ; la partie finit toujours ; le
//    resultat annonce est coherent avec les scores ;
//  - deux copies de la logique, nourries des memes coups, restent identiques a chaque coup ;
//  - la victoire du joueur 1 (la "defaite" du joueur 0) et la fin au bout de 200 coups.
#include "../regles/partie.h"
#include "verif.h"

using namespace songo;

// Petit generateur pseudo-aleatoire maison (pas de bibliotheque standard) :
// meme graine = memes parties, donc les tests donnent toujours le meme resultat.
struct Hasard {
    unsigned int etat;
    unsigned int Suivant() {
        etat = etat * 1664525u + 1013904223u;
        return etat >> 8;
    }
};

// Choisit un coup legal pour le joueur courant ; renvoie -1 s'il n'y en a aucun.
static int CoupAleatoire(const Partie& p, Hasard& h) {
    int legaux[TROUS_PAR_JOUEUR];
    int n = 0;
    const int debut = p.joueurCourant * TROUS_PAR_JOUEUR;
    for (int t = debut; t < debut + TROUS_PAR_JOUEUR; t++) {
        if (p.VerifierCoup(t) == CodeCoup::Ok) legaux[n++] = t;
    }
    if (n == 0) return -1;
    return legaux[h.Suivant() % static_cast<unsigned int>(n)];
}

static bool EtatCoherent(const Partie& p) {
    if (p.reserve[0] > SEUIL_VICTOIRE) return p.etat == Etat::VictoireJoueur0;
    if (p.reserve[1] > SEUIL_VICTOIRE) return p.etat == Etat::VictoireJoueur1;
    const int t0 = p.TotalJoueur(0);
    const int t1 = p.TotalJoueur(1);
    if (t0 > t1) return p.etat == Etat::VictoireJoueur0;
    if (t1 > t0) return p.etat == Etat::VictoireJoueur1;
    return p.etat == Etat::Egalite;
}

static void TestMilleParties() {
    Ecrire("[1000 parties jouees jusqu'au bout]\n");
    bool conservation = true, positives = true, finissent = true, jamaisBloquee = true;
    bool coherent = true, alternance = true;
    int parSeuil = 0, parManque = 0, parLimite = 0;
    int victoires0 = 0, victoires1 = 0, egalites = 0;

    for (int g = 0; g < 1000; g++) {
        Hasard h; h.etat = 1234u + static_cast<unsigned int>(g) * 7919u;
        Partie p; p.Initialiser(g % 2);
        while (!p.Terminee()) {
            const int coup = CoupAleatoire(p, h);
            if (coup < 0) { jamaisBloquee = false; break; }
            const int joueurAvant = p.joueurCourant;
            if (p.Jouer(coup) != CodeCoup::Ok) { jamaisBloquee = false; break; }
            if (p.joueurCourant == joueurAvant) alternance = false;
            if (p.plateau.Total() + p.reserve[0] + p.reserve[1] != 70) conservation = false;
            for (int i = 0; i < NB_TROUS; i++) if (p.plateau.graines[i] < 0) positives = false;
            if (p.nombreCoups > COUPS_MAX) { finissent = false; break; }
        }
        if (!p.Terminee()) { finissent = false; continue; }
        if (!EtatCoherent(p)) coherent = false;
        if (p.reserve[0] > SEUIL_VICTOIRE || p.reserve[1] > SEUIL_VICTOIRE) parSeuil++;
        else if (p.nombreCoups >= COUPS_MAX) parLimite++;
        else parManque++;
        if (p.etat == Etat::VictoireJoueur0) victoires0++;
        else if (p.etat == Etat::VictoireJoueur1) victoires1++;
        else egalites++;
    }
    Verifier(jamaisBloquee, "a chaque tour, le joueur a un coup legal tant que la partie n'est pas finie");
    Verifier(alternance, "les joueurs jouent toujours a tour de role");
    Verifier(conservation, "a chaque coup : plateau + reserves = 70 graines");
    Verifier(positives, "jamais un trou avec un nombre negatif de graines");
    Verifier(finissent, "les 1000 parties se terminent (jamais plus de 200 coups)");
    Verifier(coherent, "le resultat annonce correspond toujours aux scores");
    Verifier(victoires0 > 0 && victoires1 > 0, "les deux joueurs gagnent des parties (la logique est symetrique)");
    Verifier(parSeuil > 0, "certaines parties finissent par le seuil de 35 graines");
    Verifier(parManque > 0, "certaines parties finissent faute de graines");
    (void)parLimite; (void)egalites;
}

static void TestDeuxCopies() {
    Ecrire("[deux copies de la logique, memes coups, sur 200 parties]\n");
    bool toujoursIdentiques = true;
    for (int g = 0; g < 200; g++) {
        Hasard h; h.etat = 99u + static_cast<unsigned int>(g) * 104729u;
        Partie a, b; a.Initialiser(g % 2); b.Initialiser(g % 2);
        while (!a.Terminee()) {
            const int coup = CoupAleatoire(a, h);
            if (coup < 0) break;
            a.Jouer(coup);
            b.Jouer(coup);
            if (!a.Identique(b)) { toujoursIdentiques = false; break; }
        }
        if (!a.Identique(b)) toujoursIdentiques = false;
    }
    Verifier(toujoursIdentiques, "les deux copies sont identiques apres chaque coup, jusqu'a la fin");
}

static void VideLePlateau(Partie& p) {
    for (int i = 0; i < NB_TROUS; i++) p.plateau.graines[i] = 0;
}

static void TestVictoireJoueur1() {
    Ecrire("[victoire du joueur 1 = defaite du joueur 0]\n");
    Partie p; p.Initialiser(1);
    VideLePlateau(p);
    p.reserve[1] = 34;
    p.plateau.graines[13] = 1;   // le joueur 1 seme dans le trou 0
    p.plateau.graines[0]  = 1;   // il devient 2 : pris
    p.plateau.graines[5]  = 3;   // le joueur 0 garde des graines
    Verifier(p.Jouer(13) == CodeCoup::Ok, "coup du joueur 1 accepte");
    Verifier(p.reserve[1] == 36, "36 graines en reserve pour le joueur 1");
    Verifier(p.etat == Etat::VictoireJoueur1, "le joueur 1 gagne, le joueur 0 perd");
    Verifier(p.TotalJoueur(1) > p.TotalJoueur(0), "son total est superieur a celui de l'adversaire");
}

static void TestFinAuBoutDe200Coups() {
    Ecrire("[fin au bout de 200 coups]\n");
    Partie p; p.Initialiser(0);
    VideLePlateau(p);
    p.nombreCoups = COUPS_MAX - 1;   // un seul coup avant la limite
    p.reserve[0] = 10; p.reserve[1] = 5;
    p.plateau.graines[0] = 1;        // joueur 0 : une graine, sans prise possible
    p.plateau.graines[9] = 2;        // joueur 1 : 2 graines
    Verifier(p.etat == Etat::EnCours, "juste avant la limite, la partie est en cours");
    p.Jouer(0);
    Verifier(p.nombreCoups == COUPS_MAX, "le 200e coup est joue");
    Verifier(p.Terminee(), "la partie s'arrete au 200e coup");
    Verifier(p.TotalJoueur(0) == 11 && p.TotalJoueur(1) == 7, "totaux : 10 + 1 graine contre 5 + 2 graines");
    Verifier(p.etat == Etat::VictoireJoueur0, "celui qui a le plus grand total gagne");
}

int main() {
    TestMilleParties();
    TestDeuxCopies();
    TestVictoireJoueur1();
    TestFinAuBoutDe200Coups();
    return Bilan();
}
