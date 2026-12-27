// SongooTheme.h - Couleurs et styles inspirés de l'art camerounais.
#pragma once

#include "NKCore/NkTypes.h"

namespace nkentseu {
    namespace jeux {
        namespace songoo {

            struct NkCoul { uint8 r, g, b, a; };

            namespace theme {
                // Couleurs de base (inspirées de la terre, du bois, et des tissus)
                static const NkCoul fond          = { 20,  15,  10, 255}; // Bois très sombre
                static const NkCoul fondMotif     = { 35,  25,  18, 255}; // Motif de fond
                static const NkCoul noir          = {  0,   0,   0, 255};
                
                // Couleurs d'accent (Or, Terre, Végétation)
                static const NkCoul orange        = { 230, 120,  40, 255}; // Terre cuite
                static const NkCoul orPur         = { 255, 200,  60, 255}; // Or
                static const NkCoul orChaud       = { 210, 140,  50, 255}; // Or chaud
                static const NkCoul terreCuite    = { 160,  60,  30, 255};
                static const NkCoul vertForet     = { 50, 120,  70, 255};
                static const NkCoul brunCacao     = { 80,  40,  15, 255};
                
                // Couleurs de texte
                static const NkCoul blancChaud    = { 255, 245, 220, 255};
                static const NkCoul texteTitre    = { 255, 200,  60, 255};
                static const NkCoul texteJ1       = { 255, 210,  80, 255};
                static const NkCoul texteJ2       = { 100, 200, 255, 255};
                static const NkCoul grisDoux      = { 160, 150, 140, 255};
                
                // Boutons (état normal, survolé, appuyé)
                static const NkCoul bouton        = { 60,  35,  20, 255}; // Bois sombre
                static const NkCoul boutonHover   = { 90,  50,  30, 255}; // Bois plus clair
                static const NkCoul boutonAppui   = { 40,  20,  10, 255}; // Bois très sombre
                static const NkCoul boutonShadow  = { 10,   5,   2, 150}; // Ombre
                
                // Panneaux
                static const NkCoul panneau       = { 30,  20,  12, 230};
                static const NkCoul ok            = { 100, 180,  80, 255}; // Vert
                static const NkCoul modeIA        = { 70, 140, 220, 255}; // Bleu
                
                // Halos
                static const NkCoul halo1         = { 255, 185,  30, 255};
                static const NkCoul halo2         = { 60, 160, 255, 255};

                static const NkCoul boutonSombre  = { 35,  20,  10, 255}; // bois très sombre pour les interrupteurs
                static const NkCoul boisSombre    = { 40,  25,  15, 255}; // pour les barres de curseur
            }

            inline NkCoul NkAvecAlpha(const NkCoul &c, float a01) noexcept {
                float a = a01 < 0.f ? 0.f : (a01 > 1.f ? 1.f : a01);
                return NkCoul{c.r, c.g, c.b, (uint8)(a * 255.f)};
            }

            // Mélange deux couleurs
            inline NkCoul NkMelange(const NkCoul &a, const NkCoul &b, float t) noexcept {
                return NkCoul{
                    (uint8)(a.r + (b.r - a.r) * t),
                    (uint8)(a.g + (b.g - a.g) * t),
                    (uint8)(a.b + (b.b - a.b) * t),
                    (uint8)(a.a + (b.a - a.a) * t)
                };
            }

        } // namespace songoo
    }     // namespace jeux
} // namespace nkentseu