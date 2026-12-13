#pragma once
// Plateau : 14 trous disposes en cercle, numerotes de 0 a 13 dans le sens du semis.
//   joueur 0 : trous 0 a 6      joueur 1 : trous 7 a 13
// Rien ici ne depend de la fenetre, du son ou du reseau.

namespace songo {

constexpr int NB_TROUS = 14;
constexpr int TROUS_PAR_JOUEUR = 7;
constexpr int GRAINES_DEPART = 5;   // 14 x 5 = 70 graines
constexpr int PRISE_MIN = 2;        // on capture un trou qui contient 2, 3 ou 4 graines
constexpr int PRISE_MAX = 4;

struct Plateau {
    int graines[NB_TROUS];

    void Initialiser();
    int Total() const;               // graines encore sur le plateau
    int TotalCamp(int joueur) const; // graines dans le camp d'un joueur
};

inline int Proprietaire(int trou)   { return trou / TROUS_PAR_JOUEUR; }
inline int TrouSuivant(int trou)    { return (trou + 1) % NB_TROUS; }
inline int TrouPrecedent(int trou)  { return (trou + NB_TROUS - 1) % NB_TROUS; }

}  // namespace songo
