// SongooAssets.h - ressources embarquees dans le binaire.
#pragma once

#include "NKCore/NkTypes.h"

namespace nkentseu {
    namespace jeux {
        namespace songoo {

            struct NkSongooAsset {
                const char  *nom;       // chemin relatif, ex. "assets/hand.png"
                const uint8 *donnees;
                usize        taille;
            };

            // La liste des images sans lesquelles le jeu ne se construit pas.
            // (tools/embarquer_assets.py porte la meme liste : le static_assert
            //  de SongooAssets.cpp signale toute divergence.)
            inline constexpr const char *kSongooImagesRequises[] = {
                "assets/trou0.png",  "assets/trou1.png",  "assets/trou2.png",  "assets/trou3.png",
                "assets/trou4.png",  "assets/trou5.png",  "assets/trou6.png",  "assets/trou7.png",
                "assets/trou8.png",  "assets/trou9.png",  "assets/trou10.png", "assets/trou11.png",
                "assets/trou12.png", "assets/trou13.png", "assets/trou14.png", "assets/trou15.png",
                "assets/Background.png", "assets/hand.png", "assets/Songo'oIcon.png",
                "assets/parchemin_histoire.png",
                // Interface : boutons/logo = VOS images (tools/preparer_mes_images.py), reste = tools/generer_ui.py
                "assets/ui_btn_normal.png", "assets/ui_btn_survol.png", "assets/ui_btn_appui.png",
                "assets/ui_panel_j1.png", "assets/ui_panel_j1_on.png", "assets/ui_panel_j2.png",
                "assets/ui_panel_j2_on.png", "assets/ui_plaque.png", "assets/ui_fond_partie.png",
                "assets/ui_m_nouvelle.png", "assets/ui_m_histoire.png", "assets/ui_m_options.png",
                "assets/ui_m_credits.png", "assets/ui_m_quitter.png", "assets/ui_logo.png",
                "assets/ui_b_menu.png", "assets/ui_b_options.png", "assets/ui_b_credits.png",
            };
            inline constexpr int32 kSongooImagesRequisesN =
                static_cast<int32>(sizeof(kSongooImagesRequises) / sizeof(kSongooImagesRequises[0]));

            constexpr bool NkSongooEgal(const char *a, const char *b) noexcept {
                while (*a != '\0' && *b != '\0') {
                    if (*a != *b) { return false; }
                    ++a; ++b;
                }
                return *a == *b;
            }

            constexpr bool NkSongooPresent(const NkSongooAsset *table, int32 n, const char *nom) noexcept {
                for (int32 i = 0; i < n; ++i) {
                    if (NkSongooEgal(table[i].nom, nom) && table[i].taille > 0) { return true; }
                }
                return false;
            }

            constexpr bool NkSongooToutPresent(const NkSongooAsset *table, int32 n) noexcept {
                for (int32 i = 0; i < kSongooImagesRequisesN; ++i) {
                    if (!NkSongooPresent(table, n, kSongooImagesRequises[i])) { return false; }
                }
                return true;
            }

            bool NkSongooAssetTrouver(const char *nom, const uint8 *&donnees, usize &taille) noexcept;

        } // namespace songoo
    }     // namespace jeux
} // namespace nkentseu
