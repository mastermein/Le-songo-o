#include "sauvegarde.h"

namespace songo {

namespace {

// Format version 1 (voir FORMAT.md) : tout est ecrit octet par octet, petit-boutiste,
// pour que le fichier soit le meme sur tous les ordinateurs.
constexpr int TAILLE_ENTETE = 8;      // "SONG" + version (2) + longueur de la charge utile (2)
constexpr int TAILLE_CHARGE_V1 = 22;  // joueur, etat, coups, 2 reserves, 14 trous
constexpr int POS_SOMME = TAILLE_ENTETE + TAILLE_CHARGE_V1;   // 30

void Ecrire16(unsigned char* p, unsigned int v) {
    p[0] = static_cast<unsigned char>(v & 0xFFu);
    p[1] = static_cast<unsigned char>((v >> 8) & 0xFFu);
}
void Ecrire32(unsigned char* p, unsigned int v) {
    for (int i = 0; i < 4; i++) p[i] = static_cast<unsigned char>((v >> (8 * i)) & 0xFFu);
}
unsigned int Lire16(const unsigned char* p) {
    return static_cast<unsigned int>(p[0]) | (static_cast<unsigned int>(p[1]) << 8);
}
unsigned int Lire32(const unsigned char* p) {
    return static_cast<unsigned int>(p[0]) | (static_cast<unsigned int>(p[1]) << 8)
         | (static_cast<unsigned int>(p[2]) << 16) | (static_cast<unsigned int>(p[3]) << 24);
}

unsigned char CodeEtat(Etat e) {
    switch (e) {
        case Etat::EnCours:         return 0;
        case Etat::VictoireJoueur0: return 1;
        case Etat::VictoireJoueur1: return 2;
        case Etat::Egalite:         return 3;
    }
    return 0;
}

}  // namespace

unsigned int Crc32(const unsigned char* octets, int nombre) {
    unsigned int crc = 0xFFFFFFFFu;
    for (int i = 0; i < nombre; i++) {
        crc ^= octets[i];
        for (int bit = 0; bit < 8; bit++) {
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        }
    }
    return ~crc;
}

int EcrireSauvegarde(const Partie& partie, unsigned char* tampon, int capacite) {
    if (capacite < TAILLE_SAUVEGARDE) return 0;
    tampon[0] = 'S'; tampon[1] = 'O'; tampon[2] = 'N'; tampon[3] = 'G';
    Ecrire16(tampon + 4, VERSION_SAUVEGARDE);
    Ecrire16(tampon + 6, TAILLE_CHARGE_V1);

    unsigned char* c = tampon + TAILLE_ENTETE;
    c[0] = static_cast<unsigned char>(partie.joueurCourant);
    c[1] = CodeEtat(partie.etat);
    Ecrire16(c + 2, static_cast<unsigned int>(partie.nombreCoups));
    Ecrire16(c + 4, static_cast<unsigned int>(partie.reserve[0]));
    Ecrire16(c + 6, static_cast<unsigned int>(partie.reserve[1]));
    for (int i = 0; i < NB_TROUS; i++) c[8 + i] = static_cast<unsigned char>(partie.plateau.graines[i]);

    Ecrire32(tampon + POS_SOMME, Crc32(tampon, POS_SOMME));
    return TAILLE_SAUVEGARDE;
}

CodeLecture LireSauvegarde(const unsigned char* octets, int taille, Partie& partie) {
    if (taille < TAILLE_ENTETE) return CodeLecture::TropCourt;
    if (octets[0] != 'S' || octets[1] != 'O' || octets[2] != 'N' || octets[3] != 'G')
        return CodeLecture::MauvaisFichier;

    const unsigned int version = Lire16(octets + 4);
    if (version == 0) return CodeLecture::VersionInvalide;
    if (version > VERSION_SAUVEGARDE) return CodeLecture::VersionTropRecente;

    // Version 1 (les versions futures ajouteront ici un cas pour leur propre format,
    // en gardant celui-ci : un fichier ancien doit toujours s'ouvrir).
    const unsigned int longueur = Lire16(octets + 6);
    if (longueur != static_cast<unsigned int>(TAILLE_CHARGE_V1)) return CodeLecture::Incoherent;
    if (taille < TAILLE_SAUVEGARDE) return CodeLecture::TropCourt;
    if (taille > TAILLE_SAUVEGARDE) return CodeLecture::Incoherent;

    if (Crc32(octets, POS_SOMME) != Lire32(octets + POS_SOMME)) return CodeLecture::SommeFausse;

    // Les octets sont intacts : on verifie maintenant que la partie decrite est possible.
    const unsigned char* c = octets + TAILLE_ENTETE;
    Partie p;
    p.Initialiser(0);
    if (c[0] > 1 || c[1] > 3) return CodeLecture::Incoherent;
    p.joueurCourant = c[0];
    p.etat = c[1] == 0 ? Etat::EnCours
           : c[1] == 1 ? Etat::VictoireJoueur0
           : c[1] == 2 ? Etat::VictoireJoueur1 : Etat::Egalite;
    p.nombreCoups = static_cast<int>(Lire16(c + 2));
    p.reserve[0] = static_cast<int>(Lire16(c + 4));
    p.reserve[1] = static_cast<int>(Lire16(c + 6));
    for (int i = 0; i < NB_TROUS; i++) p.plateau.graines[i] = c[8 + i];

    if (p.nombreCoups > COUPS_MAX) return CodeLecture::Incoherent;
    if (p.plateau.Total() + p.reserve[0] + p.reserve[1] != NB_TROUS * GRAINES_DEPART)
        return CodeLecture::Incoherent;

    partie = p;   // tout est bon : on ne touche a la partie de l'appelant qu'a la fin
    return CodeLecture::Ok;
}

CodeLecture ChoisirSauvegarde(const unsigned char* a, int tailleA, const unsigned char* b, int tailleB,
                              Partie& partie, int* emplacement) {
    Partie pa, pb;
    pa.Initialiser(0);
    pb.Initialiser(0);
    const bool okA = LireSauvegarde(a, tailleA, pa) == CodeLecture::Ok;
    const bool okB = LireSauvegarde(b, tailleB, pb) == CodeLecture::Ok;

    if (okA && okB) {
        const bool prendB = pb.nombreCoups > pa.nombreCoups;
        partie = prendB ? pb : pa;
        if (emplacement) *emplacement = prendB ? 1 : 0;
        return CodeLecture::Ok;
    }
    if (okA) { partie = pa; if (emplacement) *emplacement = 0; return CodeLecture::Ok; }
    if (okB) { partie = pb; if (emplacement) *emplacement = 1; return CodeLecture::Ok; }
    if (emplacement) *emplacement = -1;
    return CodeLecture::Aucune;
}

}  // namespace songo
