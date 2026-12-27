// SongooTuto.h - le didacticiel : des positions preparees et le coup attendu.
// Aucune dependance graphique ni fichier : chaque lecon est verifiable dans le banc,
// exactement comme une regle. C'est ce qui garantit qu'un didacticiel ne "derive" pas
// quand les regles changent.
#pragma once

#include "NKCore/NkTypes.h"
#include "Songoo/SongooRegles.h"

namespace nkentseu {
    namespace jeux {
        namespace songoo {

            struct NkTutoLecon {
                const char     *titre;          // titre court de l'etape
                const char     *consigne;       // ce que le joueur doit faire
                const char     *bravo;          // felicitation, apres le coup reussi
                const char     *regle;          // la regle a retenir, toujours affichee
                int32           graines[NK_SONGOO_TROUS];
                int32           gain[2];
                NkSongooJoueur  trait;
                int32           trouAJouer;     // -1 : lecon de lecture, aucun coup attendu
                int32           gainAttendu[2];
                int32           trousVides[4];  // -1 termine la liste
                bool            finAttendue;
            };

            int32               NkTutoNombre() noexcept;
            const NkTutoLecon &NkTutoObtenir(int32 index) noexcept;

            // Pose la position de la lecon dans la partie (efface tout le reste).
            void NkTutoInstaller(NkSongooPartie &partie, int32 index) noexcept;

            // Vrai si l'etat obtenu est bien celui que la lecon annonce.
            bool NkTutoValider(const NkTutoLecon &lecon, const NkSongooPartie &apres) noexcept;

        } // namespace songoo
    }     // namespace jeux
} // namespace nkentseu
