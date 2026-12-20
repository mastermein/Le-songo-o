#pragma once
// Petit outil de test, sans fenetre ni son.
// Ecrire() est le SEUL endroit a adapter au moteur.
//   - Dans le projet : NkPrintfSortie, la sortie console du moteur (NKCore/Text/NkSortie.h).
//     Attention : dans ce moteur, NkPrintf() ne s'affiche pas, il RENVOIE une chaine formatee.
//   - SONGO_TEST_STDIO sert seulement a essayer vite sur un poste de dev, hors du projet.
#ifdef SONGO_TEST_STDIO
  #include <cstdio>
  inline void Ecrire(const char* texte) { std::fputs(texte, stdout); }
#else
  #include "NKCore/Text/NkSortie.h"
  inline void Ecrire(const char* texte) { nkentseu::NkPrintfSortie("%s", texte); }
#endif

inline int& NombreEchecs() { static int n = 0; return n; }

inline void Verifier(bool condition, const char* nom) {
    if (condition) {
        Ecrire("  OK     "); Ecrire(nom); Ecrire("\n");
    } else {
        Ecrire("  ECHEC  "); Ecrire(nom); Ecrire("\n");
        NombreEchecs()++;
    }
}

// Deux nombres a virgule sont "proches" s'ils different de moins de 0,0001.
inline bool Proche(float a, float b) {
    const float d = a - b;
    return (d < 0 ? -d : d) < 0.0001f;
}

// Code de sortie du programme : 0 si tout passe, 1 sinon (un script de tests s'en servira).
inline int Bilan() {
    Ecrire(NombreEchecs() == 0 ? "TOUT PASSE\n" : "IL Y A DES ECHECS\n");
    return NombreEchecs() == 0 ? 0 : 1;
}
