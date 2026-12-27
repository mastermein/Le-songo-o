#pragma once
// Sauvegarde d'une partie : l'etat de la partie devient une suite d'octets, et inversement.
//
// IMPORTANT : ce fichier ne lit ni n'ecrit AUCUN fichier. Il travaille sur des tableaux
// d'octets. L'ecriture sur le disque (avec les fonctions du moteur) est faite ailleurs
// (dossier sauvegarde/) et ne fait que recopier ces octets. Du coup tout se teste sans
// fenetre ni disque, y compris une fermeture brutale en plein milieu d'une ecriture.
//
// Le format est decrit dans FORMAT.md. Il porte un numero de version.
// Protection contre la fermeture brutale :
//   - une somme de controle (CRC-32) detecte tout fichier abime ou a moitie ecrit ;
//   - deux emplacements, ecrits a tour de role : si l'un est abime, l'autre est intact
//     (on perd au plus le dernier coup).
#include "partie.h"

namespace songo {

constexpr unsigned int VERSION_SAUVEGARDE = 1;
constexpr int TAILLE_SAUVEGARDE = 34;   // en octets, pour la version 1

enum class CodeLecture {
    Ok,
    TropCourt,            // fichier coupe : il manque des octets
    MauvaisFichier,       // ce n'est pas une sauvegarde de SONGO-OR
    VersionInvalide,      // numero de version impossible (0)
    VersionTropRecente,   // ecrit par une version du jeu plus recente que celle-ci
    SommeFausse,          // octets abimes : la somme de controle ne correspond pas
    Incoherent,           // octets complets mais partie impossible (par exemple 71 graines)
    Aucune                // aucun des deux emplacements ne contient de sauvegarde valide
};

// Somme de controle CRC-32 (la meme que zip et PNG). Valeur de reference : "123456789" -> 0xCBF43926.
unsigned int Crc32(const unsigned char* octets, int nombre);

// Ecrit la partie dans `tampon`. Renvoie le nombre d'octets ecrits, ou 0 si `capacite` est
// plus petite que TAILLE_SAUVEGARDE.
int EcrireSauvegarde(const Partie& partie, unsigned char* tampon, int capacite);

// Relit une sauvegarde. Si le code n'est pas Ok, `partie` n'est pas modifiee.
CodeLecture LireSauvegarde(const unsigned char* octets, int taille, Partie& partie);

// Deux emplacements (0 et 1) : relit celui qui est valide ; si les deux le sont, prend le plus
// recent (celui qui compte le plus de coups). `emplacement` recoit 0 ou 1 (ou -1 si Aucune).
CodeLecture ChoisirSauvegarde(const unsigned char* a, int tailleA, const unsigned char* b, int tailleB,
                              Partie& partie, int* emplacement);

// L'emplacement dans lequel il faut ecrire la prochaine sauvegarde : l'autre que le dernier.
inline int EmplacementSuivant(int dernier) { return dernier == 0 ? 1 : 0; }

}  // namespace songo
