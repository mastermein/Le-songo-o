#pragma once
// Un coup = semer, puis capturer. Deux fonctions simples, chacune testable seule.
#include "plateau.h"
#include "evenement.h"

namespace songo {

// Prend toutes les graines du trou et les seme une par une dans les trous suivants.
// Si le tour depasse 14 trous, on saute le trou de depart.
// Renvoie le trou ou tombe la derniere graine.
// Precondition : le trou n'est pas vide (verifiee par Partie::VerifierCoup).
int Semer(Plateau& plateau, int trou, int joueur, JournalEvenements& journal);

// Si la derniere graine est tombee chez l'adversaire et que le trou contient
// 2, 3 ou 4 graines : on les capture, puis on remonte les trous precedents
// tant qu'ils sont chez l'adversaire et contiennent 2, 3 ou 4 graines.
// Renvoie le nombre de graines capturees.
int Capturer(Plateau& plateau, int trouArrivee, int joueur, JournalEvenements& journal);

}  // namespace songo
