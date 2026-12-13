#pragma once
// Evenement : ce que la logique "raconte" a l'ecran et au son.
// Trois sortes d'evenements : un Semis, une Prise, la Fin de partie.
// La logique les cree pendant un coup ; l'ecran et le son les lisent
// puis ils sont effaces au coup suivant (journal.Vider()).
// Rien ici ne depend de la fenetre, du son ou du reseau.

namespace songo {

enum class TypeEvenement { Semis, Prise, FinDePartie };

struct Evenement {
    TypeEvenement type;
    int joueur;    // qui a joue (0 ou 1)
    int trou;      // Semis : trou qui recoit la graine ; Prise : trou vide
    int quantite;  // Prise : graines capturees ; FinDePartie : gagnant (0, 1) ou -1 si egalite

    static Evenement Semis(int joueur, int trou) {
        Evenement e; e.type = TypeEvenement::Semis;
        e.joueur = joueur; e.trou = trou; e.quantite = 1;
        return e;
    }
    static Evenement Prise(int joueur, int trou, int quantite) {
        Evenement e; e.type = TypeEvenement::Prise;
        e.joueur = joueur; e.trou = trou; e.quantite = quantite;
        return e;
    }
    static Evenement Fin(int gagnant) {
        Evenement e; e.type = TypeEvenement::FinDePartie;
        e.joueur = gagnant; e.trou = -1; e.quantite = gagnant;
        return e;
    }
};

// Un coup produit au plus 70 semis + 7 prises + 1 fin = 78 evenements.
// Le tableau est de taille fixe : pas d'allocation, donc pas de fuite possible.
constexpr int CAPACITE_JOURNAL = 128;

struct JournalEvenements {
    Evenement liste[CAPACITE_JOURNAL];
    int nombre;

    void Vider() { nombre = 0; }
    bool Ajouter(const Evenement& e) {
        if (nombre >= CAPACITE_JOURNAL) return false;
        liste[nombre] = e;
        nombre++;
        return true;
    }
};

}  // namespace songo
