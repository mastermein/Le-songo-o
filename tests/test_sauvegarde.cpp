// Tests de la sauvegarde : relire a l'identique, ouvrir une sauvegarde de la version 1,
// refuser les fichiers abimes, et survivre a une fermeture brutale. Sans fenetre ni disque.
#include "../regles/sauvegarde.h"
#include "verif.h"

using namespace songo;

// ---------- Octets de reference : la sauvegarde "version 1" d'origine ----------
// Calcules une fois avec un autre outil (Python, zlib). Si ce test echoue, c'est que le format
// a change SANS changer de numero de version : un ancien fichier ne s'ouvrirait plus.
static const unsigned char DEPART_V1[34] = {
    0x53, 0x4F, 0x4E, 0x47, 0x01, 0x00, 0x16, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x05, 0x95, 0x61,
    0xE9, 0x59 };
static const unsigned char DIX_COUPS_V1[34] = {
    0x53, 0x4F, 0x4E, 0x47, 0x01, 0x00, 0x16, 0x00, 0x00, 0x00, 0x0A, 0x00, 0x03, 0x00, 0x02, 0x00,
    0x0A, 0x00, 0x01, 0x08, 0x02, 0x01, 0x09, 0x09, 0x09, 0x00, 0x01, 0x03, 0x02, 0x0A, 0xC1, 0x52,
    0xFF, 0x24 };
static const int COUPS_SCENARIO[10] = {4, 11, 2, 10, 4, 12, 5, 9, 1, 9};

struct Hasard {
    unsigned int etat;
    unsigned int Suivant() { etat = etat * 1664525u + 1013904223u; return etat >> 8; }
};

static int CoupAleatoire(const Partie& p, Hasard& h) {
    int legaux[TROUS_PAR_JOUEUR]; int n = 0;
    const int debut = p.joueurCourant * TROUS_PAR_JOUEUR;
    for (int t = debut; t < debut + TROUS_PAR_JOUEUR; t++) if (p.VerifierCoup(t) == CodeCoup::Ok) legaux[n++] = t;
    return n == 0 ? -1 : legaux[h.Suivant() % static_cast<unsigned int>(n)];
}

// Recalcule la somme de controle d'un tableau de 34 octets (pour fabriquer des fichiers "complets mais faux").
static void RecalculerSomme(unsigned char* o) {
    const unsigned int s = Crc32(o, 30);
    for (int i = 0; i < 4; i++) o[30 + i] = static_cast<unsigned char>((s >> (8 * i)) & 0xFFu);
}

static void Copie(unsigned char* dest, const unsigned char* src, int n) { for (int i = 0; i < n; i++) dest[i] = src[i]; }

static void TestSommeDeControle() {
    Ecrire("[somme de controle]\n");
    const unsigned char essai[9] = {'1','2','3','4','5','6','7','8','9'};
    Verifier(Crc32(essai, 9) == 0xCBF43926u, "CRC-32 de \"123456789\" = valeur de reference 0xCBF43926");
}

static void TestRelireALIdentique() {
    Ecrire("[relire a l'identique]\n");
    Partie p; p.Initialiser(0);
    for (int i = 0; i < 10; i++) p.Jouer(COUPS_SCENARIO[i]);
    unsigned char o[TAILLE_SAUVEGARDE];
    Verifier(EcrireSauvegarde(p, o, TAILLE_SAUVEGARDE) == 34, "une sauvegarde fait 34 octets");
    Partie q; q.Initialiser(1);
    Verifier(LireSauvegarde(o, 34, q) == CodeLecture::Ok, "la sauvegarde se relit");
    Verifier(q.Identique(p), "la partie relue est identique a celle qui a ete enregistree");
    Verifier(EcrireSauvegarde(p, o, 33) == 0, "une memoire trop petite est refusee");

    bool toutIdentique = true;
    for (int g = 0; g < 200; g++) {
        Hasard h; h.etat = 777u + static_cast<unsigned int>(g) * 31u;
        Partie a; a.Initialiser(g % 2);
        const int arret = static_cast<int>(h.Suivant() % 60u);
        for (int k = 0; k < arret && !a.Terminee(); k++) { const int c = CoupAleatoire(a, h); if (c < 0) break; a.Jouer(c); }
        unsigned char buf[TAILLE_SAUVEGARDE]; Partie b; b.Initialiser(0);
        EcrireSauvegarde(a, buf, TAILLE_SAUVEGARDE);
        if (LireSauvegarde(buf, 34, b) != CodeLecture::Ok || !b.Identique(a)) toutIdentique = false;
    }
    Verifier(toutIdentique, "200 parties enregistrees a un moment quelconque : toutes relues a l'identique");
}

static void TestAncienneVersion() {
    Ecrire("[une sauvegarde de la version 1 s'ouvre toujours]\n");
    Partie p; p.Initialiser(1);
    Verifier(LireSauvegarde(DEPART_V1, 34, p) == CodeLecture::Ok, "la sauvegarde de reference 'depart' s'ouvre");
    Verifier(p.plateau.Total() == 70 && p.joueurCourant == 0 && p.nombreCoups == 0, "elle contient la partie de depart");
    Partie dix; dix.Initialiser(0);
    Verifier(LireSauvegarde(DIX_COUPS_V1, 34, dix) == CodeLecture::Ok, "la sauvegarde de reference 'dix coups' s'ouvre");
    Partie attendue; attendue.Initialiser(0);
    for (int i = 0; i < 10; i++) attendue.Jouer(COUPS_SCENARIO[i]);
    Verifier(dix.Identique(attendue), "elle donne exactement la partie jouee avec les 10 coups du scenario");
    unsigned char o[TAILLE_SAUVEGARDE];
    EcrireSauvegarde(attendue, o, TAILLE_SAUVEGARDE);
    bool memesOctets = true; for (int i = 0; i < 34; i++) if (o[i] != DIX_COUPS_V1[i]) memesOctets = false;
    Verifier(memesOctets, "le jeu ecrit toujours les memes octets que la version 1 d'origine");
}

static void TestFichiersRefuses() {
    Ecrire("[fichiers refuses]\n");
    Partie p; p.Initialiser(0); p.Jouer(3);
    Partie intacte = p;
    unsigned char bon[34]; EcrireSauvegarde(p, bon, 34);

    bool tousTronques = true;
    for (int n = 0; n < 34; n++) {
        Partie t; t.Initialiser(0);
        if (LireSauvegarde(bon, n, t) == CodeLecture::Ok) tousTronques = false;
    }
    Verifier(tousTronques, "un fichier coupe, quelle que soit sa longueur (0 a 33 octets), est refuse");

    bool tousAbimes = true;
    for (int i = 0; i < 34; i++) {
        for (int bit = 0; bit < 8; bit++) {
            unsigned char mauvais[34]; Copie(mauvais, bon, 34);
            mauvais[i] = static_cast<unsigned char>(mauvais[i] ^ (1u << bit));
            Partie t; t.Initialiser(0);
            if (LireSauvegarde(mauvais, 34, t) == CodeLecture::Ok) tousAbimes = false;
        }
    }
    Verifier(tousAbimes, "un seul bit change, dans n'importe quel octet : refuse (272 cas)");

    unsigned char o[40]; Copie(o, bon, 34); o[34] = 0;
    Partie t; t.Initialiser(0);
    Verifier(LireSauvegarde(o, 35, t) == CodeLecture::Incoherent, "un fichier trop long est refuse");

    unsigned char v[34];
    Copie(v, bon, 34); v[4] = 2;  v[5] = 0;
    Verifier(LireSauvegarde(v, 34, t) == CodeLecture::VersionTropRecente, "version 2 : 'ecrit par un jeu plus recent'");
    Copie(v, bon, 34); v[4] = 0;  v[5] = 0;
    Verifier(LireSauvegarde(v, 34, t) == CodeLecture::VersionInvalide, "version 0 : refusee");
    Copie(v, bon, 34); v[0] = 'X';
    Verifier(LireSauvegarde(v, 34, t) == CodeLecture::MauvaisFichier, "un autre type de fichier est reconnu comme tel");

    Copie(v, bon, 34); v[8 + 8 + 0] = static_cast<unsigned char>(v[16] + 1); RecalculerSomme(v);
    Verifier(LireSauvegarde(v, 34, t) == CodeLecture::Incoherent, "somme juste mais 71 graines : refuse");
    Copie(v, bon, 34); v[8] = 2; RecalculerSomme(v);
    Verifier(LireSauvegarde(v, 34, t) == CodeLecture::Incoherent, "somme juste mais joueur numero 2 : refuse");

    t = intacte;
    Copie(v, bon, 34); v[10] ^= 0xFF;
    LireSauvegarde(v, 34, t);
    Verifier(t.Identique(intacte), "une lecture refusee ne modifie pas la partie en cours");
}

// Fermeture brutale : le jeu s'arrete pendant l'ecriture du fichier. Deux facons de mal finir :
//  - le fichier a ete vide puis ecrit a moitie (il est COUPE) ;
//  - le fichier est ecrase sur place (debut du nouveau + fin de l'ancien, MELANGES).
static void TestFermetureBrutale() {
    Ecrire("[fermeture brutale pendant l'ecriture]\n");
    bool jamaisPerdu = true, jamaisAbime = true, auPlusUnCoup = true;

    for (int g = 0; g < 30; g++) {
        Hasard h; h.etat = 4242u + static_cast<unsigned int>(g) * 97u;
        Partie p; p.Initialiser(g % 2);
        unsigned char slot[2][TAILLE_SAUVEGARDE]; int taille[2] = {0, 0};
        int dernier = 1;                            // le prochain ecrit sera l'emplacement 0
        const int nbCoups = 6 + static_cast<int>(h.Suivant() % 25u);
        Partie avant; avant.Initialiser(0);
        bool fini = false;

        for (int k = 0; k < nbCoups; k++) {
            const int c = CoupAleatoire(p, h);
            if (c < 0 || p.Terminee()) { fini = true; break; }
            avant = p;                              // l'etat juste avant ce coup (deja enregistre)
            p.Jouer(c);
            const int cible = EmplacementSuivant(dernier);
            unsigned char nouveau[TAILLE_SAUVEGARDE];
            EcrireSauvegarde(p, nouveau, TAILLE_SAUVEGARDE);

            if (k >= 2) {   // des qu'il existe deja une sauvegarde valide a cote : on simule la panne
                for (int cut = 0; cut <= 34; cut++) {
                    for (int modele = 0; modele < 2; modele++) {
                        unsigned char essai[2][TAILLE_SAUVEGARDE]; int te[2] = {taille[0], taille[1]};
                        Copie(essai[0], slot[0], 34); Copie(essai[1], slot[1], 34);
                        if (modele == 0) {          // fichier vide puis ecrit a moitie
                            Copie(essai[cible], nouveau, cut); te[cible] = cut;
                        } else {                    // ecrase sur place : melange nouveau + ancien
                            Copie(essai[cible], nouveau, cut); te[cible] = 34;
                        }
                        Partie lu; lu.Initialiser(0); int emp = -1;
                        const CodeLecture code = ChoisirSauvegarde(essai[0], te[0], essai[1], te[1], lu, &emp);
                        if (code != CodeLecture::Ok) { jamaisPerdu = false; continue; }
                        if (!lu.Identique(avant) && !lu.Identique(p)) jamaisAbime = false;
                        if (lu.nombreCoups != avant.nombreCoups && lu.nombreCoups != p.nombreCoups) auPlusUnCoup = false;
                    }
                }
            }
            Copie(slot[cible], nouveau, 34); taille[cible] = 34; dernier = cible;   // l'ecriture normale reussit
        }
        (void)fini;
    }
    Verifier(jamaisPerdu, "apres une panne a n'importe quel octet, une sauvegarde valide est toujours retrouvee");
    Verifier(jamaisAbime, "la partie retrouvee est toujours l'etat d'avant le coup ou celui d'apres, jamais un melange");
    Verifier(auPlusUnCoup, "on perd au plus le dernier coup");

    unsigned char vide[1] = {0};
    Partie p; p.Initialiser(0); int emp = 5;
    Verifier(ChoisirSauvegarde(vide, 0, vide, 0, p, &emp) == CodeLecture::Aucune && emp == -1,
             "sans aucun fichier : 'aucune sauvegarde' (premiere partie)");
    Verifier(EmplacementSuivant(0) == 1 && EmplacementSuivant(1) == 0, "les deux emplacements alternent");
}

int main() {
    TestSommeDeControle();
    TestRelireALIdentique();
    TestAncienneVersion();
    TestFichiersRefuses();
    TestFermetureBrutale();
    return Bilan();
}

