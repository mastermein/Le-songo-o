// SongooRegles.h - les regles du Songo'o, SANS fenetre, SANS GPU, SANS son comme au 2 Zero au camer.
#pragma once

#include "NKCore/NkTypes.h"

namespace nkentseu {
    namespace jeux {
        namespace songoo {

            static const int32 NK_SONGOO_TROUS            = 14;  // 0..6 = camp J1 (haut), 7..13 = camp J2 (bas)
            static const int32 NK_SONGOO_GRAINES_DEPART   = 5;
            static const int32 NK_SONGOO_SEUIL_VICTOIRE   = 37;  // plus de la moitie de 70

            enum class NkSongooJoueur : uint8 { NK_J1 = 0, NK_J2 = 1 };
            enum class NkSongooVerdict : uint8 { NK_EGALITE = 0, NK_VICTOIRE_J1, NK_VICTOIRE_J2 };

            class NkSongooPartie {
                public:
                    NkSongooPartie() noexcept { Initialiser(); }

                    void Initialiser() noexcept;
                    bool Restaurer(const int32 trous[14], const int32 gains[2], NkSongooJoueur trait, bool finie) noexcept;

                    // ---- lecture ------------------------------------------------------
                    int32 Graines(int32 idx) const noexcept {
                        return (idx >= 0 && idx < NK_SONGOO_TROUS) ? mTrous[idx] : 0;
                    }
                    NkSongooJoueur Trait() const noexcept { return mTrait; }
                    int32 Gain(NkSongooJoueur j) const noexcept { return mGain[(int32)j]; }
                    bool  EstFinie() const noexcept { return mFinie; }
                    NkSongooVerdict Verdict() const noexcept;
                    int32 TotalGraines() const noexcept;   // trous + gains : vaut toujours 70

                    // ---- geometrie de l'anneau (sens horaire) -------------------------
                    static NkSongooJoueur CampDe(int32 idx) noexcept {
                        return idx <= 6 ? NkSongooJoueur::NK_J1 : NkSongooJoueur::NK_J2;
                    }
                    static int32 Suivant(int32 idx) noexcept;
                    static int32 Precedent(int32 idx) noexcept;
                    // Suivant, en sautant le trou d'origine du semis.
                    static int32 SuivantSemis(int32 courant, int32 origine) noexcept;

                    // ---- un coup, en etapes (l'ecran anime entre deux etapes) --------
                    bool  CoupLegal(int32 idx) const noexcept;
                    int32 Ramasser(int32 idx) noexcept;     // vide le trou, rend le nombre de graines
                    void  Deposer(int32 idx) noexcept;      // +1 graine
                    void  Capturer(int32 dernier) noexcept; // chaine de prises du camp au trait
                    void  Conclure() noexcept;              // fin de partie, sinon changement de trait

                    // ---- un coup complet, sans animation (IA, banc) -------------------
                    bool  Jouer(int32 idx) noexcept;

                    // ---- adversaire : premier trou garni du camp, -1 si camp vide ----
                    int32 CoupIA(NkSongooJoueur camp) const noexcept;

                    // Niveau 0 : debutant, coup legal au hasard, sans recherche.
                    // Niveau 1..5 : recherche respectivement 2..6 demi-coups.
                    // Ne modifie pas la partie. -1 si fini, mauvais trait ou aucun coup.
                    // graine=0 : choix deterministe ; sinon departage les meilleurs coups.
                    int32 CoupIAProfondeur(NkSongooJoueur camp, int32 niveau, uint32 graine = 0) const noexcept;

                    // ---- preparation de situations (banc) -----------------------------
                    void PoserGraines(int32 idx, int32 n) noexcept {
                        if (idx >= 0 && idx < NK_SONGOO_TROUS) { mTrous[idx] = n; }
                    }
                    void PoserTrait(NkSongooJoueur j) noexcept { mTrait = j; }
                    void PoserGain(NkSongooJoueur j, int32 g) noexcept { mGain[(int32)j] = g; }

                private:
                    bool CampVide(NkSongooJoueur camp) const noexcept;
                    void RamasserRestes() noexcept;

                    int32          mTrous[NK_SONGOO_TROUS] = {};
                    int32          mGain[2] = {0, 0};
                    NkSongooJoueur mTrait = NkSongooJoueur::NK_J1;
                    bool           mFinie = false;
            };

        } // namespace songoo
    }     // namespace jeux
} // namespace nkentseu
