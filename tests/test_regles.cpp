// Tests des regles du songo'o, un cas par fonction. Sans fenetre ni son.
#include "../regles/partie.h"
#include "verif.h"

using namespace songo;

static void VideLePlateau(Partie& p) {
    for (int i = 0; i < NB_TROUS; i++) p.plateau.graines[i] = 0;
}

static void TestDepart() {
    Ecrire("[depart]\n");
    Partie p; p.Initialiser(0);
    Verifier(p.plateau.Total() == 70, "70 graines au depart");
    Verifier(p.plateau.graines[0] == 5 && p.plateau.graines[13] == 5, "5 graines par trou");
    Verifier(p.joueurCourant == 0, "le joueur 0 commence quand on le demande");
    Partie q; q.Initialiser(1);
    Verifier(q.joueurCourant == 1, "le joueur 1 commence quand on le demande");
}

static void TestSemisSimple() {
    Ecrire("[semis simple]\n");
    Partie p; p.Initialiser(0);
    CodeCoup c = p.Jouer(3);   // 5 graines : trous 4,5,6,7,8
    Verifier(c == CodeCoup::Ok, "coup accepte");
    Verifier(p.plateau.graines[3] == 0, "trou de depart vide");
    Verifier(p.plateau.graines[4] == 6 && p.plateau.graines[8] == 6, "graines semees une par une");
    Verifier(p.plateau.graines[9] == 5, "le semis s'arrete au 5e trou");
    Verifier(p.reserve[0] == 0, "pas de prise (le trou d'arrivee a 6 graines)");
    Verifier(p.joueurCourant == 1, "le tour passe a l'adversaire");
}

static void TestGrandSemis() {
    Ecrire("[grand semis : on saute le trou de depart]\n");
    Partie p; p.Initialiser(0);
    VideLePlateau(p);
    p.plateau.graines[0] = 14;
    p.plateau.graines[8] = 1;
    p.Jouer(0);
    Verifier(p.plateau.graines[0] == 0, "le trou de depart reste vide");
    Verifier(p.plateau.graines[1] == 2, "le trou 1 recoit 2 graines (il est servi deux fois)");
    Verifier(p.plateau.graines[8] == 2, "un trou normal recoit 1 graine");
    Verifier(p.plateau.Total() + p.reserve[0] + p.reserve[1] == 15, "aucune graine perdue");
}

static void TestPriseEnChaine() {
    Ecrire("[prise en chaine]\n");
    Partie p; p.Initialiser(0);
    VideLePlateau(p);
    p.plateau.graines[6]  = 2;   // sera semee en 7 et 8
    p.plateau.graines[7]  = 1;   // devient 2
    p.plateau.graines[8]  = 2;   // devient 3
    p.plateau.graines[12] = 4;   // l'adversaire garde des graines : la partie continue
    p.Jouer(6);
    Verifier(p.reserve[0] == 5, "3 + 2 graines capturees");
    Verifier(p.plateau.graines[8] == 0 && p.plateau.graines[7] == 0, "trous captures vides");
    Verifier(p.plateau.graines[12] == 4, "le trou 12 n'est pas touche");
    Verifier(p.etat == Etat::EnCours, "la partie continue");
}

static void TestPasDePrise() {
    Ecrire("[pas de prise]\n");
    Partie p; p.Initialiser(0);
    VideLePlateau(p);
    p.plateau.graines[6] = 1;
    p.plateau.graines[7] = 5;    // devient 6 : trop pour etre pris
    p.plateau.graines[12] = 1;
    p.Jouer(6);
    Verifier(p.reserve[0] == 0, "6 graines : pas de prise");
    Partie q; q.Initialiser(0);
    VideLePlateau(q);
    q.plateau.graines[2] = 1;
    q.plateau.graines[3] = 1;    // devient 2, mais c'est son propre camp
    q.plateau.graines[12] = 1;
    q.Jouer(2);
    Verifier(q.reserve[0] == 0, "on ne capture jamais dans son propre camp");
}

static void TestCoupsRefuses() {
    Ecrire("[coups refuses]\n");
    Partie p; p.Initialiser(0);
    Partie avant = p;
    Verifier(p.Jouer(9) == CodeCoup::PasSonTrou, "trou de l'adversaire refuse");
    Verifier(p.Jouer(-1) == CodeCoup::TrouInvalide, "trou -1 refuse");
    Verifier(p.Jouer(14) == CodeCoup::TrouInvalide, "trou 14 refuse");
    Verifier(p.Identique(avant), "un coup refuse ne change rien");
    p.plateau.graines[2] = 0;
    Verifier(p.Jouer(2) == CodeCoup::TrouVide, "trou vide refuse");
}

static void TestFinParManqueDeGraines() {
    Ecrire("[fin : l'adversaire n'a plus de graines]\n");
    Partie p; p.Initialiser(0);
    VideLePlateau(p);
    p.plateau.graines[0] = 3;    // reste dans le camp du joueur 0
    p.plateau.graines[6] = 2;
    p.plateau.graines[7] = 1;
    p.plateau.graines[8] = 2;
    p.Jouer(6);                  // prend 3 + 2 : le joueur 1 n'a plus rien
    Verifier(p.reserve[0] == 5, "5 graines capturees");
    Verifier(p.etat == Etat::VictoireJoueur0, "5 + 3 graines restantes = 8 contre 0 : victoire");
    Verifier(p.Jouer(0) == CodeCoup::PartieFinie, "plus aucun coup une fois la partie finie");
}

static void TestSeuilDeVictoire() {
    Ecrire("[victoire au-dela de 35 graines]\n");
    Partie p; p.Initialiser(0);
    VideLePlateau(p);
    p.reserve[0] = 34;
    p.plateau.graines[6] = 1;
    p.plateau.graines[7] = 1;
    p.plateau.graines[12] = 3;
    p.Jouer(6);                  // prend 2 : 36 graines
    Verifier(p.reserve[0] == 36, "36 graines en reserve");
    Verifier(p.etat == Etat::VictoireJoueur0, "victoire immediate au-dela de 35");
}

static void TestEgalite() {
    Ecrire("[egalite]\n");
    Partie p; p.Initialiser(0);
    VideLePlateau(p);
    p.reserve[0] = 34;
    p.reserve[1] = 35;
    p.plateau.graines[0] = 1;    // le joueur 1 n'a rien : la partie s'arrete
    p.Jouer(0);
    Verifier(p.TotalJoueur(0) == 35 && p.TotalJoueur(1) == 35, "35 contre 35");
    Verifier(p.etat == Etat::Egalite, "egalite");
}

static void TestEvenements() {
    Ecrire("[evenements pour l'ecran et le son]\n");
    Partie p; p.Initialiser(0);
    p.Jouer(3);
    int semis = 0;
    for (int i = 0; i < p.journal.nombre; i++) {
        if (p.journal.liste[i].type == TypeEvenement::Semis) semis++;
    }
    Verifier(semis == 5, "5 evenements 'semis' pour 5 graines");
    Verifier(p.journal.liste[0].trou == 4 && p.journal.liste[4].trou == 8, "dans l'ordre du semis");
}

int main() {
    TestDepart();
    TestSemisSimple();
    TestGrandSemis();
    TestPriseEnChaine();
    TestPasDePrise();
    TestCoupsRefuses();
    TestFinParManqueDeGraines();
    TestSeuilDeVictoire();
    TestEgalite();
    TestEvenements();
    return Bilan();
}
