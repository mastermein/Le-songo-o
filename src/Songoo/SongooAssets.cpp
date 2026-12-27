#include "Songoo/SongooAssets.h"
#include "Songoo/SongooAssetsDonnees.h"   // GENERE par tools/embarquer_assets.py

namespace nkentseu {
    namespace jeux {
        namespace songoo {

            // Le jeu ne se construit pas s'il manque une image. Le message dit quoi faire.
            static_assert(NkSongooToutPresent(kSongooAssets, kSongooAssetsN),
                          "Songo'o : une image obligatoire manque dans les ressources embarquees. "
                          "Relancez  python tools/embarquer_assets.py <dossier contenant assets/ et audio/>  "
                          "(la liste des images requises est dans SongooAssets.h).");

            bool NkSongooAssetTrouver(const char *nom, const uint8 *&donnees, usize &taille) noexcept {
                for (int32 i = 0; i < kSongooAssetsN; ++i) {
                    if (NkSongooEgal(kSongooAssets[i].nom, nom) && kSongooAssets[i].taille > 0) {
                        donnees = kSongooAssets[i].donnees;
                        taille  = kSongooAssets[i].taille;
                        return true;
                    }
                }
                return false;
            }

        } // namespace songoo
    }     // namespace jeux
} // namespace nkentseu
